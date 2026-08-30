param(
    [string[]]$Scenario,
    [switch]$SkipBuild,
    [switch]$ListOnly
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$scenarioDirectory = Join-Path $PSScriptRoot 'scenarios'
$viewerExecutable = Join-Path $repositoryRoot 'tools\rerun\bin\rerun.exe'
$viewerInstaller = Join-Path $repositoryRoot 'tools\rerun\install_viewer.ps1'

function ConvertTo-BashLiteral {
    param([Parameter(Mandatory)][string]$Value)

    $escapedQuote = -join @(
        [char]39, [char]34, [char]39, [char]34, [char]39
    )
    return "'" + $Value.Replace("'", $escapedQuote) + "'"
}

function Invoke-WslCommand {
    param([Parameter(Mandatory)][string]$Command)

    & wsl.exe bash -lc $Command
    if ($LASTEXITCODE -ne 0) {
        throw "WSL command failed with exit code $LASTEXITCODE."
    }
}

$scenarios = @(
    Get-ChildItem -LiteralPath $scenarioDirectory -File -Filter '*.json' |
        Where-Object { $_.Name -notmatch '\.schema\.json$' } |
        Sort-Object Name |
        ForEach-Object {
            $definition = Get-Content -LiteralPath $_.FullName -Raw |
                ConvertFrom-Json
            if (-not $definition.name) {
                throw "Scenario '$($_.FullName)' does not define a name."
            }
            [pscustomobject]@{
                Id = $_.BaseName
                Name = [string]$definition.name
                File = $_
            }
        }
)

if ($scenarios.Count -eq 0) {
    throw "No scenario was found in '$scenarioDirectory'."
}

if ($Scenario) {
    $requested = @($Scenario | ForEach-Object { $_.Trim() })
    $selected = @(
        $scenarios | Where-Object {
            $requested -contains $_.Id -or $requested -contains $_.Name
        }
    )
    $missing = @(
        $requested | Where-Object {
            $candidate = $_
            -not ($scenarios | Where-Object {
                $_.Id -eq $candidate -or $_.Name -eq $candidate
            })
        }
    )
    if ($missing.Count -gt 0) {
        throw "Unknown scenario(s): $($missing -join ', '). Use -ListOnly to list available scenarios."
    }
    $scenarios = $selected
}

if ($ListOnly) {
    $scenarios | Select-Object Id, Name | Format-Table -AutoSize
    exit 0
}

if (-not (Get-Command wsl.exe -ErrorAction SilentlyContinue)) {
    throw 'WSL is required by the visual laboratory launcher.'
}

if (-not (Test-Path -LiteralPath $viewerExecutable -PathType Leaf)) {
    Write-Host 'Installing the pinned Rerun viewer...' -ForegroundColor Cyan
    & $viewerInstaller
}

$quotedWindowsRoot = ConvertTo-BashLiteral $repositoryRoot
$wslRepositoryRoot = (
    & wsl.exe bash -lc "wslpath -a -u -- $quotedWindowsRoot" |
        Out-String
).Trim()
if ($LASTEXITCODE -ne 0 -or -not $wslRepositoryRoot) {
    throw "Cannot resolve the repository path inside WSL."
}
$quotedRoot = ConvertTo-BashLiteral $wslRepositoryRoot

if (-not $SkipBuild) {
    Write-Host 'Configuring and building the visual laboratory...' -ForegroundColor Cyan
    Invoke-WslCommand "cd $quotedRoot && cmake --preset lab && cmake --build --preset lab --parallel"
}

$failures = [System.Collections.Generic.List[string]]::new()
foreach ($entry in $scenarios) {
    $scenarioPath = "test/lab/scenarios/$($entry.File.Name)"
    $outputPath = "test/artifacts/visual/$($entry.Id)"
    Write-Host "`n=== $($entry.Name) [$($entry.Id)] ===" -ForegroundColor Cyan
    Write-Host 'Use the PowerShell window to start and finish the interactive run.'

    try {
        Invoke-WslCommand (
            "cd $quotedRoot && ./build/lab/test/lab/beyond-the-stars.lab " +
            "--scenario $(ConvertTo-BashLiteral $scenarioPath) " +
            "--output $(ConvertTo-BashLiteral $outputPath) --live"
        )
    } catch {
        $failures.Add($entry.Id)
        Write-Host "Scenario '$($entry.Id)' failed: $($_.Exception.Message)" `
            -ForegroundColor Red
    }
}

if ($failures.Count -gt 0) {
    throw "Visual scenario failure(s): $($failures -join ', ')."
}

Write-Host "`nAll $($scenarios.Count) visual scenario(s) passed." `
    -ForegroundColor Green
Write-Host "Artifacts: $(Join-Path $repositoryRoot 'test\artifacts\visual')"
