[CmdletBinding()]
param(
    [string]$HostUrl = $env:SONAR_HOST_URL,

    [switch]$SkipBindings,

    [switch]$SkipMinecraft
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")).Path

if (-not $HostUrl) {
    throw "Set SONAR_HOST_URL or pass -HostUrl with the SonarQube server URL."
}
if (-not $env:SONAR_TOKEN) {
    throw "Set SONAR_TOKEN before running Sonar analysis."
}
if ($SkipBindings -and $SkipMinecraft) {
    throw "At least one Java project must be selected for Sonar analysis."
}

$previousHostUrl = $env:SONAR_HOST_URL
try {
    $env:SONAR_HOST_URL = $HostUrl

    if (-not $SkipBindings) {
        $bindingsRoot = Join-Path $repositoryRoot "bindings\java"
        Write-Host "Analyzing the BeyondTheStars Java SDK..."
        & (Join-Path $bindingsRoot "gradlew.bat") -p $bindingsRoot check sonar
        if ($LASTEXITCODE -ne 0) {
            throw "Java SDK Sonar analysis failed with exit code $LASTEXITCODE."
        }
    }

    if (-not $SkipMinecraft) {
        $minecraftRoot = Join-Path $repositoryRoot "platforms\minecraft"
        Write-Host "Analyzing the BeyondTheStars Minecraft platform..."
        & (Join-Path $minecraftRoot "gradlew.bat") -p $minecraftRoot test build sonar
        if ($LASTEXITCODE -ne 0) {
            throw "Minecraft Sonar analysis failed with exit code $LASTEXITCODE."
        }
    }
} finally {
    $env:SONAR_HOST_URL = $previousHostUrl
}
