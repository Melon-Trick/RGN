$ErrorActionPreference = "Stop"

$repositoryRoot = Resolve-Path (Join-Path $PSScriptRoot "../..")
Push-Location $repositoryRoot
try {
    & npx.cmd --yes jscpd@4.0.5 `
        modules/rgn-engine/include `
        modules/rgn-engine/internal `
        modules/rgn-engine/src `
        modules/rgn-java/src/main/java `
        modules/rgn-studio/src modules/rgn-studio/include modules/rgn-studio/tests tools/scene
    if ($LASTEXITCODE -ne 0) {
        throw "Source duplication audit failed with exit code $LASTEXITCODE"
    }
}
finally {
    Pop-Location
}
