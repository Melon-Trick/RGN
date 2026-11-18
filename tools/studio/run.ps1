param([Parameter(ValueFromRemainingArguments = $true)][string[]]$StudioArguments)
$ErrorActionPreference = 'Stop'
$repository = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $repository
try {
    & (Join-Path $repository 'gradlew.bat') ':rgn-studio:buildProduct' '--console=plain'
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & (Join-Path $repository 'build/gradle/products/rgn-studio/native/Windows/rgn.studio.exe') @StudioArguments
    exit $LASTEXITCODE
} finally {
    Pop-Location
}
