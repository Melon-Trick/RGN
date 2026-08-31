[CmdletBinding()]
param(
    [string]$Image = "jetbrains/qodana-jvm-community:2026.2",

    [switch]$Pull
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")).Path
$auditRoot = Join-Path $repositoryRoot "build\Windows\qodana"
$cacheRoot = Join-Path $auditRoot "cache"
$timestamp = [DateTime]::UtcNow.ToString("yyyyMMddTHHmmssZ")
$outputDirectory = Join-Path $auditRoot "reports\$timestamp"

$docker = Get-Command docker -ErrorAction SilentlyContinue
if (-not $docker) {
    throw "Docker is required to run the versioned IntelliJ inspections."
}

& $docker.Source info --format "{{.ServerVersion}}" *> $null
if ($LASTEXITCODE -ne 0) {
    throw "Docker Desktop is installed but its engine is not running. Start Docker Desktop and retry."
}

New-Item -ItemType Directory -Force -Path $outputDirectory, $cacheRoot | Out-Null

if ($Pull) {
    Write-Host "Updating the Qodana Community JVM image..."
    & $docker.Source pull $Image
    if ($LASTEXITCODE -ne 0) {
        throw "Docker could not pull $Image."
    }
}

$arguments = @(
    "run"
    "--rm"
    "--volume", "${repositoryRoot}:/data/project"
    "--volume", "${outputDirectory}:/data/results"
    "--volume", "${cacheRoot}:/data/cache"
)
if ($env:QODANA_TOKEN) {
    $arguments += @("--env", "QODANA_TOKEN")
}
$arguments += $Image

Write-Host "Running IntelliJ inspections for the Java SDK and Minecraft platform..."
& $docker.Source @arguments
if ($LASTEXITCODE -ne 0) {
    throw "Qodana inspections failed with exit code $LASTEXITCODE."
}

$reports = @(Get-ChildItem $outputDirectory -Recurse -File)
if ($reports.Count -eq 0) {
    throw "Qodana finished without producing an inspection report."
}

Write-Host "IntelliJ/Qodana reports: $outputDirectory"
$reports |
    Sort-Object FullName |
    Select-Object FullName, Length |
    Format-Table -AutoSize
