[CmdletBinding()]
param(
    [ValidateSet("json", "xml", "plain")]
    [string]$Format = "xml",

    [switch]$ChangedFilesOnly,

    [string]$IdeaHome
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")).Path
$auditRoot = Join-Path $repositoryRoot "build\Windows\intellij-inspections"
$cacheRoot = Join-Path $auditRoot "cache"
$properties = Join-Path $auditRoot "inspect.properties"
$timestamp = [DateTime]::UtcNow.ToString("yyyyMMddTHHmmssZ")
$reportRoot = Join-Path $auditRoot "reports\$timestamp"

if (-not $IdeaHome) {
    $jetBrainsRoot = Join-Path $env:ProgramFiles "JetBrains"
    $idea = Get-ChildItem $jetBrainsRoot -Directory -Filter "IntelliJ IDEA *" |
        Sort-Object Name -Descending |
        Select-Object -First 1
    if (-not $idea) {
        throw "No IntelliJ IDEA installation was found under $jetBrainsRoot."
    }
    $IdeaHome = $idea.FullName
}

$inspector = Join-Path $IdeaHome "bin\inspect.bat"
if (-not (Test-Path -LiteralPath $inspector -PathType Leaf)) {
    throw "The IntelliJ IDEA command-line inspector was not found: $inspector"
}

$runningIdea = @(Get-Process idea64 -ErrorAction SilentlyContinue)
if ($runningIdea.Count -gt 0) {
    throw "Close IntelliJ IDEA before running the headless inspector. The IDE already performs these inspections while it is open."
}

$projects = [ordered]@{
    "java-sdk" = Join-Path $repositoryRoot "bindings\java"
    "minecraft" = Join-Path $repositoryRoot "platforms\minecraft"
}

New-Item -ItemType Directory -Force -Path $reportRoot, $cacheRoot | Out-Null

$normalizedCacheRoot = $cacheRoot.Replace('\', '/')
@(
    "idea.config.path=$normalizedCacheRoot/config"
    "idea.system.path=$normalizedCacheRoot/system"
    "idea.log.path=$normalizedCacheRoot/log"
    "idea.plugins.path=$normalizedCacheRoot/config/plugins"
) | Set-Content -LiteralPath $properties -Encoding utf8NoBOM

$previousProperties = $env:IDEA_PROPERTIES
try {
    $env:IDEA_PROPERTIES = $properties

    foreach ($entry in $projects.GetEnumerator()) {
        $projectRoot = $entry.Value
        $profile = Join-Path $projectRoot ".idea\inspectionProfiles\Project_Default.xml"
        $outputDirectory = Join-Path $reportRoot $entry.Key

        if (-not (Test-Path -LiteralPath $profile -PathType Leaf)) {
            throw "The IntelliJ inspection profile is missing: $profile"
        }
        New-Item -ItemType Directory -Force -Path $outputDirectory | Out-Null

        $arguments = @(
            $projectRoot
            $profile
            $outputDirectory
            "-format", $Format
            "-v2"
        )
        if ($ChangedFilesOnly) {
            $arguments += "-changes"
        }

        Write-Host "Running IntelliJ inspections for $($entry.Key)..."
        & $inspector @arguments
        if ($LASTEXITCODE -ne 0) {
            throw "IntelliJ inspections for $($entry.Key) failed with exit code $LASTEXITCODE."
        }

        $reports = @(Get-ChildItem $outputDirectory -Recurse -File)
        if ($reports.Count -eq 0) {
            throw "IntelliJ finished without producing a report for $($entry.Key)."
        }
    }
} finally {
    $env:IDEA_PROPERTIES = $previousProperties
}

Write-Host "IntelliJ inspection reports: $reportRoot"
Get-ChildItem $reportRoot -Recurse -File |
    Sort-Object FullName |
    Select-Object FullName, Length |
    Format-Table -AutoSize
