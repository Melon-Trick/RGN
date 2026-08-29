$ErrorActionPreference = 'Stop'

$destinationDirectory = Join-Path $PSScriptRoot 'bin'
$destination = Join-Path $destinationDirectory 'rerun.exe'
$temporary = "$destination.download"
$expected = 'ae45b74dd0bcf87892ecebe208478b6387b0f7c32c45cc2b1e0d1f38038fd475'
$url = 'https://github.com/rerun-io/rerun/releases/download/0.31.1/rerun-cli-0.31.1-x86_64-pc-windows-msvc.exe'

New-Item -ItemType Directory -Path $destinationDirectory -Force | Out-Null
Invoke-WebRequest -Uri $url -OutFile $temporary
$actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $temporary).Hash.ToLowerInvariant()
if ($actual -ne $expected) {
    Remove-Item -LiteralPath $temporary
    throw "Rerun checksum mismatch: expected $expected, received $actual"
}
Move-Item -LiteralPath $temporary -Destination $destination -Force
& $destination analytics disable
Write-Host "Rerun 0.31.1 installed at $destination"
