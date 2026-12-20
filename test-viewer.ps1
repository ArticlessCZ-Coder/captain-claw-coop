# Run two instances in isolated directories. The viewer must never save.
param([ValidateRange(5,120)][int]$TimeoutSeconds = 20, [switch]$PublicRooms, [switch]$Interrupt)
# Opt in to a real HTTPS room. Codes stay in anonymous pipes only.
function Start-Companion($Command) {
    $info = [Diagnostics.ProcessStartInfo]::new()
    $info.FileName = "$src\claw-link.exe"
    $info.WorkingDirectory = $src
    $info.CreateNoWindow = $true
    $info.UseShellExecute = $false
    $info.RedirectStandardInput = $true
    $info.RedirectStandardOutput = $true
    $child = [Diagnostics.Process]::Start($info)
    $child.StandardInput.WriteLine($Command)
    return $child
}
function Read-Response($Child, $Pattern) {
    # INFO lines are diagnostics for log.txt; skip them, print them for the record.
    $deadline=[DateTime]::Now.AddSeconds(45)
    while ($true) {
        $left=[int]($deadline-[DateTime]::Now).TotalMilliseconds
        $line=$Child.StandardOutput.ReadLineAsync()
        if ($left -le 0 -or !$line.Wait($left)) {throw 'WebRTC pairing failed'}
        if ($line.Result -like 'INFO *') {Write-Host "  link: $($line.Result.Substring(5))"; continue}
        if ($line.Result -notmatch $Pattern) {throw 'WebRTC pairing failed'}
        return $Matches[1]
    }
}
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
    $viewer = $null
    $sender = $receiver = $relay = $null
    try {
        $watch = [Diagnostics.Stopwatch]::StartNew()
        do {
            if ($p.HasExited -or $watch.Elapsed.TotalSeconds -gt $TimeoutSeconds) { throw 'Host startup failed' }
            Start-Sleep -Milliseconds 100
            $log = Get-Content "$dir\log.txt" -Raw -ErrorAction SilentlyContinue
        } until ($log -match 'Scarlet regrouped' -and $log -match 'Loopback port (\d+)')
        $port = $Matches[1]
        $client = (New-Item -ItemType Directory -Path "$dir\viewer").FullName
        Get-ChildItem -LiteralPath $dir -File | Where-Object { $_.Name -notin 'log.txt','COOP-SAVES.XML','SAVES.XML' } | Copy-Item -Destination $client
        Copy-Item -LiteralPath "$dir\scarlet-frames" -Destination $client -Recurse
        if ($PublicRooms) {
            $sender = Start-Companion "host $port"
            $code = Read-Response $sender '^CODE ([A-Z2-9]{8})$'
            $receiver = Start-Companion "join $code"
            $port = Read-Response $receiver '^READY ([0-9]+)$'
            $null = Read-Response $sender '^READY ([0-9]+)$'
            'Public room and WebRTC connected'
        }
        # Forward packets locally, then interrupt both directions for four seconds.
        if ($Interrupt) {
            $relay = [Net.Sockets.UdpClient]::new([Net.IPEndPoint]::new([Net.IPAddress]::Loopback,0))
            $hostEndpoint = [Net.IPEndPoint]::new([Net.IPAddress]::Loopback,[int]$port)
            $source = [Net.IPEndPoint]::new([Net.IPAddress]::Loopback,0)
            $guestEndpoint = $null
            $port = $relay.Client.LocalEndPoint.Port
            $breakAt = -1
        }
        $viewer = Start-Process -FilePath "$client\openclaw-coop.exe" -WorkingDirectory $client -ArgumentList "--online-view $port" -PassThru -WindowStyle Hidden
        $watch.Restart()
        if ($Interrupt) {
            do {
                $now = $watch.ElapsedMilliseconds
                if ($now -gt 1000*$TimeoutSeconds -or $viewer.HasExited -or $p.HasExited) {throw 'Reconnect timed out'}
                while ($relay.Available) {
                    $packet = $relay.Receive([ref]$source)
                    if ($breakAt -ge 0 -and $now-$breakAt -lt 4000) {continue}
                    if ($source.Port -eq $hostEndpoint.Port) {
                        if ($guestEndpoint) {[void]$relay.Send($packet,$packet.Length,$guestEndpoint)}
                    } else {
                        $guestEndpoint=$source
                        [void]$relay.Send($packet,$packet.Length,$hostEndpoint)
                    }
                }
                Start-Sleep -Milliseconds 8
                $log = Get-Content "$client\log.txt" -Raw -ErrorAction SilentlyContinue
                if ($breakAt -lt 0 -and $log -match 'Received 20 complete frames') {$breakAt=$now}
            } until ($log -match '(?s)Received 20 complete frames.*Viewer reconnecting.*Viewer joined.*Received 20 complete frames')
            'PASS 4 second interruption, handshake and 20 fresh frames'
        }
        do {
            Start-Sleep -Milliseconds 200
            if ($viewer.HasExited -or $p.HasExited -or $watch.Elapsed.TotalSeconds -gt $TimeoutSeconds) { throw 'No complete remote frame' }
            $log = Get-Content "$client\log.txt" -Raw -ErrorAction SilentlyContinue
        } until ($log -match 'First complete frame, actors (\d+)')
        if ([int]$Matches[1] -lt 3) {throw 'Missing scene actors'}
        do {
            Start-Sleep -Milliseconds 100
            if ($viewer.HasExited -or $p.HasExited -or $watch.Elapsed.TotalSeconds -gt $TimeoutSeconds) { throw 'Stream stalled before 20 complete frames' }
            $log = Get-Content "$client\log.txt" -Raw -ErrorAction SilentlyContinue
        } until ($log -match 'Received 20 complete frames')
        if ($viewer.HasExited -or $p.HasExited) {throw 'Game exited during transfer'}
        if (Test-Path "$client\COOP-SAVES.XML") {throw 'Viewer wrote a save'}
        Get-Content "$client\log.txt" | Select-String '\[ONLINE\]|ERROR' | Select-Object -Last 10
        Get-Content "$dir\log.txt" | Select-String '\[ONLINE\]' | Select-Object -Last 5
    } catch {
        Get-Content "$dir\log.txt" -Tail 10
        Get-Content "$dir\viewer\log.txt" -Tail 15 -ErrorAction SilentlyContinue
        throw
    } finally {
        if ($relay) {$relay.Dispose()}
        foreach ($companion in @($sender,$receiver)) {
            if ($companion) {
                $companion.StandardInput.Close()
                if (!$companion.WaitForExit(3000)) {$companion.Kill(); $companion.WaitForExit()}
                $companion.Dispose()
            }
        }
        foreach ($process in @($viewer,$p)) {
            if ($process) {
                if (!$process.HasExited) { $process.Kill(); $process.WaitForExit() }
                $process.Dispose()
            }
        }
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
