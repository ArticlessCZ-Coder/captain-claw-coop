# Run two instances in isolated directories. The viewer must never save.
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
    $viewer = $null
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
        $viewer = Start-Process -FilePath "$client\openclaw-coop.exe" -WorkingDirectory $client -ArgumentList "--online-view $port" -PassThru -WindowStyle Hidden
        $watch.Restart()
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
