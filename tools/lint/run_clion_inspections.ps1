[CmdletBinding()]
param(
    [ValidateSet("json", "xml", "plain")]
    [string]$Format = "json",

    [switch]$ChangedFilesOnly
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$profile = Join-Path $PSScriptRoot "clion_inspection_profile.xml"

$runningClion = Get-Process -Name "clion64", "clion" `
    -ErrorAction SilentlyContinue
if ($runningClion) {
    throw "Close CLion before running headless inspections. CLion does not allow a second inspection instance."
}

$jetBrainsRoot = Join-Path $env:ProgramFiles "JetBrains"
$clion = Get-ChildItem $jetBrainsRoot -Directory -Filter "CLion *" |
    Sort-Object Name -Descending |
    Select-Object -First 1
if (-not $clion) {
    throw "No CLion installation was found under $jetBrainsRoot."
}

$inspector = Join-Path $clion.FullName "bin\inspect.bat"
if (-not (Test-Path $inspector)) {
    throw "The CLion command-line inspector was not found: $inspector"
}
if (-not (Test-Path $profile)) {
    throw "The project inspection profile is missing: $profile"
}

$timestamp = [DateTime]::UtcNow.ToString("yyyyMMddTHHmmssZ")
$outputDirectory = Join-Path $repositoryRoot `
    "build\Windows\clion-inspections\$timestamp"
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null

$arguments = @(
    $repositoryRoot,
    $profile,
    $outputDirectory,
    "-format", $Format,
    "-v2"
)
if ($ChangedFilesOnly) {
    $arguments += "-changes"
}

Write-Host "Running CLion inspections. This can take several minutes..."
& $inspector @arguments
if ($LASTEXITCODE -ne 0) {
    throw "CLion inspections failed with exit code $LASTEXITCODE."
}

$reports = @(Get-ChildItem $outputDirectory -Recurse -File)
if ($reports.Count -eq 0) {
    throw "CLion finished without producing an inspection report."
}

Write-Host "CLion inspection reports: $outputDirectory"
$reports | Select-Object FullName, Length | Format-Table -AutoSize
