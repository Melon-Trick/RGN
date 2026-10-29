$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../../..')).Path
$scratch = (Resolve-Path -LiteralPath (Join-Path $workspace 'build/lab-step-receipt-20261029')).Path
$buildRoot = (Resolve-Path -LiteralPath (Join-Path $workspace 'build')).Path
if (-not $scratch.StartsWith($buildRoot + [IO.Path]::DirectorySeparatorChar)) { throw 'Scratch outside build' }
$qualification = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'qualification.json') -Raw | ConvertFrom-Json
$evidence = Join-Path $PSScriptRoot 'evidence.tar.xz'
if ((Get-FileHash -LiteralPath $evidence -Algorithm SHA256).Hash.ToLowerInvariant() -ne $qualification.archive_sha256) { throw 'Archive mismatch' }
& python -X utf8 (Join-Path $PSScriptRoot 'verify.py') --check-source
if ($LASTEXITCODE -ne 0) { throw 'Evidence verification failed' }
$scratchItems = @(Get-ChildItem -LiteralPath $scratch -Recurse -Force)
if (@($scratchItems | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count -ne 0) { throw 'Scratch contains reparse point' }
$ownerFiles = @($scratchItems | Where-Object { -not $_.PSIsContainer })
$ownerBytes = ($ownerFiles | Measure-Object Length -Sum).Sum
if ($ownerFiles.Count -ne $qualification.owner_files -or $ownerBytes -ne $qualification.owner_bytes) { throw 'Scratch changed since archive' }
$cacheItems = @()
foreach ($entry in $qualification.cache_files.PSObject.Properties) {
    $path = (Resolve-Path -LiteralPath (Join-Path $workspace $entry.Name)).Path
    $allowed = (Resolve-Path -LiteralPath (Join-Path $workspace 'build/Windows/editor/test/lab')).Path
    if (-not $path.StartsWith($allowed + [IO.Path]::DirectorySeparatorChar)) { throw 'Cache outside Lab output owner' }
    $item = Get-Item -LiteralPath $path
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Cache reparse point' }
    if ($item.Length -ne $entry.Value.bytes -or (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -ne $entry.Value.sha256) { throw 'Cache changed since archive' }
    $cacheItems += $item
}
# Verify every owned byte against the archive before retiring the bounded owner.
& python -X utf8 -c 'import tarfile,hashlib; from pathlib import Path; a=tarfile.open(Path("test/benchmarks/reports/lab-step-receipt-20261029/evidence.tar.xz")); owner=Path("build/lab-step-receipt-20261029"); assert all(hashlib.sha256(p.read_bytes()).digest()==hashlib.sha256(a.extractfile("owner/"+p.relative_to(owner).as_posix()).read()).digest() for p in owner.rglob("*") if p.is_file())'
if ($LASTEXITCODE -ne 0) { throw 'Owned bytes changed since archive' }
$cacheBytes = ($cacheItems | Measure-Object Length -Sum).Sum
foreach ($item in $cacheItems) { Remove-Item -LiteralPath $item.FullName }
foreach ($relative in @('ground-physics-contracts', 'artifacts/procedural_hills', 'physics-admission-contracts')) {
    $directory = (Resolve-Path -LiteralPath (Join-Path $workspace ('build/Windows/editor/test/lab/' + $relative))).Path
    if (-not $directory.StartsWith($allowed + [IO.Path]::DirectorySeparatorChar)) { throw 'Directory outside owner' }
    if (@(Get-ChildItem -LiteralPath $directory -Recurse -File -Force).Count -ne 0) { throw 'Unarchived files remain' }
    if (@(Get-ChildItem -LiteralPath $directory -Recurse -Force | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count -ne 0) { throw 'Directory reparse point' }
    Remove-Item -LiteralPath $directory -Recurse
}
Remove-Item -LiteralPath $scratch -Recurse
[ordered]@{
    archive_verified = $true
    owner_files_removed = $ownerFiles.Count
    owner_bytes_removed = $ownerBytes
    cache_files_removed = $cacheItems.Count
    cache_bytes_removed = $cacheBytes
    total_logical_bytes_removed = $ownerBytes + $cacheBytes
    owner_remaining = Test-Path -LiteralPath $scratch
    vhd_contraction_claimed = $false
    active_builds_and_references_preserved = $true
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json') -Encoding utf8
Get-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json')
