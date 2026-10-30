[CmdletBinding()]
param(
    [switch]$Check,
    [string]$Executable
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

function Find-ClangFormat {
    if ($Executable) {
        if (-not (Test-Path -LiteralPath $Executable)) {
            throw "clang-format was not found at: $Executable"
        }
        return (Resolve-Path -LiteralPath $Executable).Path
    }

    $command = Get-Command clang-format.exe -ErrorAction SilentlyContinue
    if (-not $command) {
        $command = Get-Command clang-format -ErrorAction SilentlyContinue
    }
    if ($command) {
        return $command.Source
    }

    $jetBrainsRoot = Join-Path $env:ProgramFiles "JetBrains"
    $installations = @(Get-ChildItem $jetBrainsRoot -Directory -Filter "CLion *" `
        -ErrorAction SilentlyContinue | Sort-Object Name -Descending)
    foreach ($installation in $installations) {
        $candidates = @(
            (Join-Path $installation.FullName `
                "bin\clang\win\x64\bin\clang-format.exe"),
            (Join-Path $installation.FullName `
                "plugins\clion-radler\DotFiles\windows-x64\clang-format.exe")
        )
        foreach ($candidate in $candidates) {
            if (Test-Path -LiteralPath $candidate) {
                return $candidate
            }
        }
    }

    throw "clang-format 22 is required. Install LLVM 22 or CLion 2025.3+."
}

function Get-OwnedSources {
    $trackedFiles = & git -c "safe.directory=*" `
        -C $repositoryRoot ls-files --cached --others --exclude-standard -- `
        "*.c" "*.cc" "*.cpp" "*.h" "*.hpp"
    if ($LASTEXITCODE -ne 0) {
        throw "git could not enumerate the repository source files."
    }

    $ownedRoots = '^(modules/rgn-engine/|test/lab/|test/benchmarks/|modules/rgn-studio/(src|include|tests)/|tools/scene/)'
    $externalSources = '^modules/rgn-engine/.*/navigation/(avoidance/reciprocal|ground/(build|query))/'
    $migratedSources = '/navigation/ground/build/ground_builder_contours[^/]*\.(cpp|h)$'
    $generatedSources = '^modules/rgn-engine/include/rgn/(configuration_defaults|navigation/configuration/navigation_defaults)\.h$'
    return @($trackedFiles |
        ForEach-Object { $_ -replace '\\', '/' } |
        Where-Object {
            $_ -match $ownedRoots -and ($_ -notmatch $externalSources -or $_ -match $migratedSources) -and $_ -notmatch $generatedSources -and $_ -notmatch '^test/benchmarks/reports/'
        } |
        ForEach-Object { Join-Path $repositoryRoot $_ } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } |
        Sort-Object -Unique)
}

$clangFormat = Find-ClangFormat
$version = & $clangFormat --version
if ($LASTEXITCODE -ne 0 -or $version -notmatch 'version\s+(\d+)') {
    throw "Unable to determine the clang-format version."
}
if ([int]$Matches[1] -ne 22) {
    throw "clang-format 22 is required for reproducible output; found: $version"
}

$sources = Get-OwnedSources
if ($sources.Count -eq 0) {
    throw "No first-party C or C++ source files were found."
}

$mode = if ($Check) { "Checking" } else { "Formatting" }
Write-Host "$mode $($sources.Count) files with $version"

$batchSize = 100
$failed = $false
for ($offset = 0; $offset -lt $sources.Count; $offset += $batchSize) {
    $last = [Math]::Min($offset + $batchSize - 1, $sources.Count - 1)
    $batch = $sources[$offset..$last]
    if ($Check) {
        & $clangFormat --dry-run --Werror --style=file --fallback-style=none -- $batch
    } else {
        & $clangFormat -i --style=file --fallback-style=none -- $batch
    }
    if ($LASTEXITCODE -ne 0) {
        $failed = $true
    }
}

if ($failed) {
    throw "clang-format found formatting violations. Run this script without -Check."
}

Write-Host "clang-format completed successfully."
