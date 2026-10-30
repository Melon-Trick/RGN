[CmdletBinding()]
param(
    [ValidateSet("json", "xml", "plain")]
    [string]$Format = "xml",

    [switch]$ChangedFilesOnly,

    [string]$Scope = "modules/rgn-engine",

    [string]$ClionHome
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\..")).Path
$profile = Join-Path $PSScriptRoot "clion_inspection_profile.xml"
$auditRoot = Join-Path $repositoryRoot "build\Windows\clion-inspections"
$cacheRoot = Join-Path $auditRoot "cache"
$properties = Join-Path $auditRoot "inspect.properties"

if (-not $ClionHome) {
    $jetBrainsRoot = Join-Path $env:ProgramFiles "JetBrains"
    $clion = Get-ChildItem $jetBrainsRoot -Directory -Filter "CLion *" |
        Sort-Object Name -Descending |
        Select-Object -First 1
    if (-not $clion) {
        throw "No CLion installation was found under $jetBrainsRoot."
    }
    $ClionHome = $clion.FullName
}

$inspector = Join-Path $ClionHome "bin\inspect.bat"
if (-not (Test-Path -LiteralPath $inspector -PathType Leaf)) {
    throw "The CLion command-line inspector was not found: $inspector"
}
if (-not (Test-Path -LiteralPath $profile -PathType Leaf)) {
    throw "The project inspection profile is missing: $profile"
}

$resolvedScope = (Resolve-Path -LiteralPath (Join-Path $repositoryRoot $Scope)).Path
$timestamp = [DateTime]::UtcNow.ToString("yyyyMMddTHHmmssZ")
$outputDirectory = Join-Path $auditRoot "reports\$timestamp"
New-Item -ItemType Directory -Force -Path $outputDirectory, $cacheRoot | Out-Null

$normalizedCacheRoot = $cacheRoot.Replace('\', '/')
@(
    "idea.config.path=$normalizedCacheRoot/config"
    "idea.system.path=$normalizedCacheRoot/system"
    "idea.log.path=$normalizedCacheRoot/log"
    "idea.plugins.path=$normalizedCacheRoot/config/plugins"
) | Set-Content -LiteralPath $properties -Encoding utf8NoBOM

$arguments = @(
    $repositoryRoot,
    $profile,
    $outputDirectory,
    "-format", $Format,
    "-v2",
    "-d", $resolvedScope
)
if ($ChangedFilesOnly) {
    $arguments += "-changes"
}

Write-Host "Running CLion inspections for '$Scope'. This can take several minutes..."
$previousProperties = $env:CLION_PROPERTIES
try {
    $env:CLION_PROPERTIES = $properties
    & $inspector @arguments
    if ($LASTEXITCODE -ne 0) {
        throw "CLion inspections failed with exit code $LASTEXITCODE."
    }
} finally {
    $env:CLION_PROPERTIES = $previousProperties
}

$reports = @(Get-ChildItem $outputDirectory -Recurse -File)
if ($reports.Count -eq 0) {
    throw "CLion finished without producing an inspection report."
}

Write-Host "CLion inspection reports: $outputDirectory"
$reports | Select-Object FullName, Length | Format-Table -AutoSize

if ($Format -eq "xml") {
    $unusedIncludeReport = Join-Path $outputDirectory "CppUnusedIncludeDirective.xml"
    if (Test-Path -LiteralPath $unusedIncludeReport -PathType Leaf) {
        [xml]$document = Get-Content -LiteralPath $unusedIncludeReport -Raw
        $problems = @($document.problems.problem)
        Write-Host "CLion reported $($problems.Count) possibly unused includes:"
        foreach ($problem in $problems) {
            $file = $problem.file -replace '^file://\$PROJECT_DIR\$/', ''
            Write-Host "  ${file}:$($problem.line) $($problem.highlighted_element)"
        }
    } else {
        Write-Host "CLion reported no possibly unused includes."
    }
}
