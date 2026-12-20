# Windows maintainer entry point. This builds locally and never publishes.
param([ValidatePattern('^v[0-9]{4}\.[0-9]{2}\.[0-9]{2}\.[0-9]{3}$')][string]$Tag)
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    foreach ($tool in 'go','git','node','python') { $null=Get-Command $tool }
    if (!(Test-Path -LiteralPath 'Build_Release\CLAW.REZ')) {throw 'Add your own CLAW.REZ for the integration tests.'}
    if (!(Test-Path -LiteralPath 'online\node_modules\wrangler')) {throw 'Run npm ci in online/ once before testing.'}
    # Prevent a mismatch between the compiled game and the source archive.
    $dirty=git status --porcelain -- OpenClaw Box2D ThirdParty libwap MidiProc CMakeLists.txt build_win.sh online updater Build_Release/online-service.txt Build_Release/scarlet-frames Build_Release/duo-voice Build_Release/scarlet-voice
    if ($LASTEXITCODE -ne 0 -or $dirty) {throw "Commit game sources and media before packaging. $dirty"}
    if (!$Tag) {
        $prefix=Get-Date -Format "'v'yyyy.MM.dd."
        $published=@(git tag --list "$prefix*")
        if ($LASTEXITCODE) {throw 'Cannot list local tags'}
        $serial=0
        do {
            if (++$serial -gt 999) {throw 'Daily serial limit reached'}
            $Tag=$prefix+$serial.ToString('000')
        } while ((Test-Path -LiteralPath "Build_Release\Release\$Tag") -or $Tag -in $published)
    }
    if (Test-Path -LiteralPath "Build_Release\Release\$Tag\Captain-Claw-Coop-Windows.zip") {throw 'Pick a fresh tag'}
    Write-Output "Building $Tag"
    & "$env:ProgramFiles\Git\bin\bash.exe" build_win.sh
    if ($LASTEXITCODE) {throw 'Game build failed'}
    & .\online\build.ps1
    Push-Location updater
    try {
        go vet ./...
        if ($LASTEXITCODE) {throw 'Updater checks failed'}
        go test -count=1 .
        if ($LASTEXITCODE) {throw 'Updater tests failed'}
        go build -trimpath -ldflags '-s -w' -o ..\Build_Release\Update.exe .
        if ($LASTEXITCODE) {throw 'Updater build failed'}
    } finally {Pop-Location}
    & .\test-coop.ps1
    & .\test-online.ps1
    & .\test-viewer.ps1 -Interrupt -TimeoutSeconds 35
    Push-Location online
    try {
        node test.mjs --bridge
        if ($LASTEXITCODE) {throw 'Local signalling test failed'}
        node games.mjs
        if ($LASTEXITCODE) {throw 'Menu test failed'}
    } finally {Pop-Location}
    python tools\package_windows.py $Tag
    if ($LASTEXITCODE) {throw 'ZIP verification failed'}
} finally {Pop-Location}
