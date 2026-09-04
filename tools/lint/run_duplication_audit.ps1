$ErrorActionPreference = "Stop"

$repositoryRoot = Resolve-Path (Join-Path $PSScriptRoot "../..")
Push-Location $repositoryRoot
try {
    & npx.cmd --yes jscpd@4.0.5 `
        native/include `
        native/internal `
        native/src `
        bindings/java/src/main/java `
        platforms/minecraft/common `
        platforms/minecraft/fabric-26.1
    if ($LASTEXITCODE -ne 0) {
        throw "Source duplication audit failed with exit code $LASTEXITCODE"
    }
}
finally {
    Pop-Location
}
