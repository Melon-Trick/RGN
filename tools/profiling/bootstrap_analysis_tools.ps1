param(
    [switch]$InstallSystem
)

$ErrorActionPreference = "Stop"
$scriptPath = $PSScriptRoot -replace '\\', '/'
$wslPath = (wsl wslpath -a $scriptPath).Trim()
if (-not $wslPath) {
    throw "Unable to resolve the profiling tools directory in WSL."
}

$arguments = @("$wslPath/bootstrap_analysis_tools.sh")
if ($InstallSystem) {
    $arguments += "--install-system"
} else {
    $arguments += "--fetch-only"
}

wsl bash @arguments
if ($LASTEXITCODE -ne 0) {
    throw "Analysis toolkit bootstrap failed."
}
