$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../../..')).Path
$buildRoot = (Resolve-Path -LiteralPath (Join-Path $workspace 'build')).Path
$scratch = (Resolve-Path -LiteralPath (Join-Path $workspace 'build/ground-seam-response-20261029')).Path
if (-not $scratch.StartsWith($buildRoot + [IO.Path]::DirectorySeparatorChar)) { throw 'Scratch outside build' }
$q = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'qualification.json') -Raw | ConvertFrom-Json
$archive = Join-Path $PSScriptRoot 'evidence.tar.xz'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne $q.archive_sha256) { throw 'Archive changed' }
& python -X utf8 (Join-Path $PSScriptRoot 'verify.py') --check-source
if ($LASTEXITCODE -ne 0) { throw 'Evidence verification failed' }
$items = @(Get-ChildItem -LiteralPath $scratch -Force -Recurse)
if (@($items | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count -ne 0) { throw 'Scratch reparse point' }
$files = @($items | Where-Object { -not $_.PSIsContainer })
$bytes = ($files | Measure-Object Length -Sum).Sum
if ($files.Count -ne $q.owner_files -or $bytes -ne $q.raw_bytes) { throw 'Scratch changed since archive' }
& python -X utf8 -c 'import tarfile,hashlib; from pathlib import Path; a=tarfile.open("test/benchmarks/reports/ground-seam-contract-20261029/evidence.tar.xz"); o=Path("build/ground-seam-response-20261029"); assert all(hashlib.sha256(p.read_bytes()).digest()==hashlib.sha256(a.extractfile("owner/"+p.relative_to(o).as_posix()).read()).digest() for p in o.rglob("*") if p.is_file())'
if ($LASTEXITCODE -ne 0) { throw 'Owned file differs from archive' }
$relativeDirs = @('tools/editor/route-trace-contracts', 'test/lab/ground-physics-contracts', 'test/lab/artifacts/procedural_hills')
$allowedDirs = @($relativeDirs | ForEach-Object { (Resolve-Path -LiteralPath (Join-Path $workspace ('build/Windows/editor/' + $_))).Path })
foreach ($directory in $allowedDirs) {
    if (-not $directory.StartsWith($buildRoot + [IO.Path]::DirectorySeparatorChar)) { throw 'Output directory outside build' }
    if ((Get-Item -LiteralPath $directory).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Output root reparse point' }
}
$cache = @()
foreach ($entry in $q.cache_files.PSObject.Properties) {
    $path = (Resolve-Path -LiteralPath (Join-Path $workspace $entry.Name)).Path
    if (@($allowedDirs | Where-Object { $path.StartsWith($_ + [IO.Path]::DirectorySeparatorChar) }).Count -ne 1) { throw 'Output outside named owners' }
    $item = Get-Item -LiteralPath $path
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Output reparse point' }
    if ($item.Length -ne $entry.Value.bytes -or (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -ne $entry.Value.sha256) { throw 'Output changed since derived evidence' }
    $cache += $item
}
$cacheBytes = ($cache | Measure-Object Length -Sum).Sum
foreach ($item in $cache) { Remove-Item -LiteralPath $item.FullName }
foreach ($directory in $allowedDirs) {
    if (@(Get-ChildItem -LiteralPath $directory -File -Recurse -Force).Count -ne 0) { throw 'Unowned output remains' }
    if (@(Get-ChildItem -LiteralPath $directory -Force -Recurse | Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }).Count -ne 0) { throw 'Output child reparse point' }
    Remove-Item -LiteralPath $directory -Recurse
}
Remove-Item -LiteralPath $scratch -Recurse
[ordered]@{
    archive_verified = $true
    owner_files_removed = $files.Count
    owner_bytes_removed = $bytes
    cache_files_removed = $cache.Count
    cache_bytes_removed = $cacheBytes
    cache_retention = 'Discarded experiment outputs only; lost case raw retained, positive reports reduced to validated input/route/outcome/metric projection and complete hash inventory'
    total_logical_bytes_removed = $bytes + $cacheBytes
    owner_remaining = Test-Path -LiteralPath $scratch
    active_builds_and_references_preserved = $true
    vhd_contraction_claimed = $false
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json') -Encoding utf8
Get-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json')
