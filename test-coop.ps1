# Windows release smoke test. Only disposable saves in a fresh directory.
param([ValidateRange(1,11)][int[]]$Levels = (1..11), [ValidateRange(3,120)][int]$Seconds = 6)
$ErrorActionPreference = 'Stop'
$src = Join-Path $PSScriptRoot 'Build_Release'
$tmpRoot = (Resolve-Path -LiteralPath ([IO.Path]::GetTempPath())).Path
$name = 'openclaw-test-' + [guid]::NewGuid().ToString('N')
$dir = (New-Item -ItemType Directory -Path (Join-Path $tmpRoot $name)).FullName
try {
    Get-ChildItem -LiteralPath $src -File | Where-Object {
        $_.Extension -in '.dll','.ttf','.rez','.zip','.tga' -or
        $_.Name -in 'config.xml','MENU.xml','MidiProc.exe','openclaw-coop.exe'
    } | Copy-Item -Destination $dir
    Copy-Item -LiteralPath "$src\scarlet-frames" -Destination $dir -Recurse
    foreach ($n in $Levels) {
        @"
<GameSaves><Level><LevelNumber>$n</LevelNumber><LevelName>Test</LevelName>
<Checkpoint><CheckpointNumber>0</CheckpointNumber><Score>0</Score>
<Health>100</Health><Lives>3</Lives><BulletCount>10</BulletCount>
<MagicCount>5</MagicCount><DynamiteCount>3</DynamiteCount>
<ScarletHealth>64</ScarletHealth><ScarletWeapon>1</ScarletWeapon>
</Checkpoint></Level></GameSaves>
"@ | Set-Content -LiteralPath "$dir\COOP-SAVES.XML" -Encoding ASCII
        Set-Content -LiteralPath "$dir\log.txt" -Value ''
        $p = Start-Process -FilePath "$dir\openclaw-coop.exe" -WorkingDirectory $dir -ArgumentList '--coop-continue' -PassThru -WindowStyle Hidden
        try {
            $exited = $p.WaitForExit($Seconds * 1000)
        } finally {
            if (!$p.HasExited) { $p.Kill(); $p.WaitForExit() }
            $p.Dispose()
        }
        $log = Get-Content -LiteralPath "$dir\log.txt" -Raw
        if ($exited -or $log -notmatch "\[COOP\] Level $n at " -or
            $log -notmatch '\[COOP\] Scarlet regrouped' -or $log -match 'CRASH:|FATAL') {
            Get-Content -LiteralPath "$dir\log.txt" -Tail 20
            throw "Level $n failed. Increase -Seconds on slower machines."
        }
        Write-Output "Level $n OK"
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
