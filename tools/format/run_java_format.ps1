[CmdletBinding()]
param(
    [switch]$Check
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")).Path
$task = if ($Check) { "spotlessCheck" } else { "spotlessApply" }
$projects = @(
    Join-Path $repositoryRoot "bindings\java"
    Join-Path $repositoryRoot "platforms\minecraft"
)

foreach ($projectRoot in $projects) {
    Write-Host "Running $task in $projectRoot..."
    & (Join-Path $projectRoot "gradlew.bat") -p $projectRoot $task
    if ($LASTEXITCODE -ne 0) {
        throw "$task failed in $projectRoot with exit code $LASTEXITCODE."
    }
}
