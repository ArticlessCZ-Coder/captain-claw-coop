# Build the Windows companion and collect notices for the binary release.
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot 'bridge')
try {
    $out = (Resolve-Path '..\..\Build_Release').Path
    go mod verify
    if ($LASTEXITCODE) {throw 'Module verification failed'}
    go build -trimpath -o "$out\claw-link.exe" .
    if ($LASTEXITCODE) {throw 'Bridge build failed'}
    $licenses = @("Go runtime", (Get-Content -Raw -LiteralPath "$(go env GOROOT)\LICENSE"))
    $deps = go list -deps -f '{{if .Module}}{{.Module.Dir}}{{end}}' . | Sort-Object -Unique
    if ($LASTEXITCODE) {throw 'Dependency list failed'}
    foreach ($dep in $deps) {
        if (!$dep -or $dep -eq (Get-Location).Path) {continue}
        $file = Get-ChildItem -LiteralPath $dep -File -Filter 'LICENSE*' | Select-Object -First 1
        if (!$file) {throw "Missing license in $dep"}
        $licenses += (Split-Path $dep -Leaf), (Get-Content -Raw -LiteralPath $file.FullName -Encoding UTF8)
    }
    $licenses | Set-Content -LiteralPath "$out\claw-link-notices.txt" -Encoding UTF8
} finally {Pop-Location}
