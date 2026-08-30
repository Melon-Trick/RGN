[CmdletBinding()]
param(
    [ValidateNotNullOrEmpty()]
    [string]$Benchmark = "all",

    [ValidateRange(1, 100)]
    [int]$Repetitions = 3,

    [switch]$SkipBuild,
    [switch]$List
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

function ConvertTo-BashLiteral {
    param([Parameter(Mandatory)][string]$Value)

    $escapedQuote = -join @(
        [char]39, [char]34, [char]39, [char]34, [char]39
    )
    return "'" + $Value.Replace("'", $escapedQuote) + "'"
}

$quotedWindowsRoot = ConvertTo-BashLiteral $repositoryRoot
$wslRoot = (
    & wsl.exe bash -lc "wslpath -a -u -- $quotedWindowsRoot" |
        Out-String
).Trim()
if ($LASTEXITCODE -ne 0 -or -not $wslRoot) {
    throw "Cannot resolve the repository path inside WSL."
}

$arguments = @(
    "bash",
    "$wslRoot/tools/profiling/run_flamegraphs.sh"
)
if ($List) {
    $arguments += "--list"
} else {
    $arguments += @("--benchmark", $Benchmark, "--repetitions", "$Repetitions")
    if ($SkipBuild) {
        $arguments += "--skip-build"
    }
}

& wsl.exe @arguments
if ($LASTEXITCODE -ne 0) {
    throw "The WSL flamegraph run failed."
}
