# Forward stdio and arguments directly to WSL, including MCP JSON-RPC streams.
$ErrorActionPreference = 'Stop'
$distribution = if ($env:BTS_CBM_WSL_DISTRO) { $env:BTS_CBM_WSL_DISTRO } else { 'Ubuntu' }
$wslOptions = @('-d', $distribution)
if ($env:BTS_CBM_WSL_USER) { $wslOptions += @('-u', $env:BTS_CBM_WSL_USER) }
# One WSL invocation: a preliminary wslpath process can consume piped MCP stdin.
& wsl.exe @wslOptions --cd $PSScriptRoot.Replace('\', '/') -- bash ./run.sh @args
exit $LASTEXITCODE
