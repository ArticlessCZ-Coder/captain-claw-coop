# Launch a real host in a disposable directory. This script is the second
# process and deliberately implements the protocol independently of C++.
param([ValidateRange(5,120)][int]$TimeoutSeconds = 20)
$ErrorActionPreference = 'Stop'
$src = Join-Path $PSScriptRoot 'Build_Release'
$tmpRoot = (Resolve-Path -LiteralPath ([IO.Path]::GetTempPath())).Path
$name = 'openclaw-net-' + [guid]::NewGuid().ToString('N')
$dir = (New-Item -ItemType Directory -Path (Join-Path $tmpRoot $name)).FullName
try {
    Get-ChildItem -LiteralPath $src -File | Where-Object {
        $_.Extension -in '.dll','.ttf','.rez','.zip','.tga' -or
        $_.Name -in 'config.xml','MENU.xml','MidiProc.exe','openclaw-coop.exe'
    } | Copy-Item -Destination $dir
    Copy-Item -LiteralPath "$src\scarlet-frames" -Destination $dir -Recurse
    $p = Start-Process -FilePath "$dir\openclaw-coop.exe" -WorkingDirectory $dir -ArgumentList '--online-loopback' -PassThru -WindowStyle Hidden
    $udp = [Net.Sockets.UdpClient]::new()
    try {
        $watch = [Diagnostics.Stopwatch]::StartNew()
        do {
            if ($p.HasExited -or $watch.Elapsed.TotalSeconds -gt $TimeoutSeconds) { throw 'Host startup failed' }
            Start-Sleep -Milliseconds 100
            $log = Get-Content "$dir\log.txt" -Raw -ErrorAction SilentlyContinue
        } until ($log -match 'Scarlet regrouped' -and $log -match 'Loopback port (\d+)')
        $udp.Connect('127.0.0.1',[int]$Matches[1])
        $udp.Client.ReceiveTimeout = 1500
        $peer = [Net.IPEndPoint]::new([Net.IPAddress]::Loopback,0)
        $session = Get-Random -Minimum 1 -Maximum 2147483647
        function Send-GamePacket([int]$kind,[int[]]$payload=@(),[int]$version=1) {
            $bytes = [Collections.Generic.List[byte]]::new()
            foreach ($word in (@(0x434c4157,$version,$kind,$session) + $payload)) {
                $bytes.AddRange([BitConverter]::GetBytes([Net.IPAddress]::HostToNetworkOrder([int]$word)))
            }
            [void]$udp.Send($bytes.ToArray(),$bytes.Count)
        }
        function Receive-GamePacket([int]$kind) {
            $bytes = $udp.Receive([ref]$peer)
            $length = if ($kind -eq 5) {64} else {16}
            if ($bytes.Length -ne $length) { throw "Bad length $($bytes.Length)" }
            $words = for ($i=0; $i -lt $length; $i+=4) {
                [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes,$i))
            }
            if ($words[0] -ne 0x434c4157 -or $words[1] -ne 1 -or $words[2] -ne $kind -or $words[3] -ne $session) {
                throw "Unexpected header $words"
            }
            return $words
        }
        Send-GamePacket -kind 1 -version 2
        $null = Receive-GamePacket 3
        Send-GamePacket 1
        $null = Receive-GamePacket 2
        $state = Receive-GamePacket 5
        $startX = $state[10]
        $clawX = $state[7]
        $times = @()
        # Axis fields use 0/1/2 for negative/neutral/positive. Cycle once.
        foreach ($seq in 1..16) {
            $bits = if ($seq -le 6) {6} else {5}
            if ($seq -eq 2) { $bits += 256 }
            $sent = $watch.ElapsedMilliseconds
            Send-GamePacket 4 @($seq,$bits)
            Send-GamePacket 4 @($seq,4)
            Send-GamePacket 4 @(($seq-1),4)
            Send-GamePacket 4 @(($seq+100),15)
            $last = $state[4]
            do {
                $state = Receive-GamePacket 5
                if ($state[4] -le $last -or $state[5] -gt $seq) { throw "Invalid sequence $state" }
                if ($watch.ElapsedMilliseconds - $sent -gt 2000) { throw 'Input not acknowledged' }
            } until ($state[5] -eq $seq)
            $times += $watch.ElapsedMilliseconds - $sent
        }
        if ($state[10] -lt ($startX + 25) -or $state[7] -ne $clawX -or $state[13] -ne 1) {
            throw "Movement or weapon mismatch $startX -> $state"
        }
        Send-GamePacket 4 @(17,4)
        $before = $state[10]
        $cutoff = $watch.ElapsedMilliseconds + 700
        do { $state = Receive-GamePacket 5 } until ($watch.ElapsedMilliseconds -gt $cutoff)
        $stopped = $state[10]
        foreach ($i in 1..4) { $state = Receive-GamePacket 5 }
        if ($stopped -ge $before -or [math]::Abs($state[10]-$stopped) -gt 1) { throw "Neutral timeout failed $before -> $stopped -> $($state[10]), ack $($state[5])" }
        # Cycle back to knives. Keep sending neutral packets between presses.
        $seq = 17
        function Send-KnifeInput([int]$bits, [int]$duration) {
            $end = $watch.ElapsedMilliseconds + $duration
            do {
                $script:seq++
                Send-GamePacket 4 @($script:seq,$bits)
                do {
                    $sample = Receive-GamePacket 5
                    if ($watch.ElapsedMilliseconds -gt $end + 2000) { throw 'Knife input not acknowledged' }
                } until ($sample[5] -eq $script:seq)
            } until ($watch.ElapsedMilliseconds -ge $end)
            return $sample
        }
        foreach ($i in 1..2) {
            $null = Send-KnifeInput 261 55
            $state = Send-KnifeInput 5 80
        }
        if ($state[13] -ne 0 -or $state[14] -ne 3) { throw "Expected three knives $state" }
        foreach ($count in 2,1,0,0) {
            $null = Send-KnifeInput 69 60
            $state = Send-KnifeInput 5 700
            if ($state[14] -ne $count) { throw "Expected $count knives, got $state" }
        }
        foreach ($count in 1,2,3) {
            $deadline = $watch.ElapsedMilliseconds + 5500
            do {
                $state = Send-KnifeInput 5 80
                if ($watch.ElapsedMilliseconds -gt $deadline) { throw "Refill timeout $state" }
            } until ($state[14] -ge $count)
            if ($state[14] -ne $count) { throw "Skipped a knife $state" }
        }
        "PASS: three throws, empty input, three single refills."
        Send-GamePacket 6
        $stats = $times | Measure-Object -Average -Maximum
        "PASS: version, 16 inputs, ordering, movement $startX -> $before, weapon, timeout. Input to snapshot avg $([math]::Round($stats.Average,1)) ms, max $($stats.Maximum) ms."
    } catch {
        Get-Content "$dir\log.txt" -Tail 16 -ErrorAction SilentlyContinue
        throw
    } finally {
        $udp.Dispose()
        if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() }
        $p.Dispose()
    }
} finally {
    $actual = (Resolve-Path -LiteralPath $dir).Path
    # The game starts MidiProc.exe for music and killing the game leaves it
    # running, which locks the file and keeps the directory from being removed.
    # Only copies from this test directory are stopped.
    Get-Process MidiProc -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -and $_.Path.StartsWith($actual, [StringComparison]::OrdinalIgnoreCase) } |
        ForEach-Object { $_.Kill(); $_.WaitForExit() }
    if ($actual -eq (Join-Path $tmpRoot $name)) {
        Remove-Item -LiteralPath $actual -Recurse -Force
    }
}
