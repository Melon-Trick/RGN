$ErrorActionPreference = "Stop"

$repositoryRoot = Resolve-Path (Join-Path $PSScriptRoot "../..")
Push-Location $repositoryRoot
try {
    & npx.cmd --yes jscpd@4.0.5 `
        native/include `
        native/internal `
        native/src `
        modules/rgn-java/src/main/java `
        tools/editor/src tools/editor/include tools/editor/tests tools/scene
    if ($LASTEXITCODE -ne 0) {
        throw "Source duplication audit failed with exit code $LASTEXITCODE"
    }
}
finally {
    Pop-Location
}
