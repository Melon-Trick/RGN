$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../../..')).Path
python -B (Join-Path $PSScriptRoot 'verify.py') --check-source
if ($LASTEXITCODE) { throw 'Evidence/source verification failed' }
$reader = @'
import sys,tarfile
with tarfile.open(sys.argv[1], 'r:xz') as source:
    print(source.extractfile('retirement.json').read().decode())
'@
$inventory = $reader | python -B - (Join-Path $PSScriptRoot 'evidence.tar.xz') | ConvertFrom-Json
if ($LASTEXITCODE) { throw 'Cannot read retirement inventory' }
$allowed = @('build/java-module-layout-20261030', 'build/java-module-legacy-20261030', 'build/jm-temp')
$tracked = @(git -C $workspace ls-files -- $allowed)
if ($LASTEXITCODE -or $tracked.Count) { throw 'Retirement owner contains tracked files' }
$plans = @()
foreach ($entry in $inventory.PSObject.Properties) {
    if ($entry.Name -notin $allowed) { throw 'Unexpected owner' }
    $target = [IO.Path]::GetFullPath((Join-Path $workspace $entry.Name))
    if (-not $target.StartsWith($workspace + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) { throw 'Owner escapes workspace' }
    $ancestor = Get-Item -LiteralPath $target -Force
    while ($ancestor.FullName -ne $workspace) {
        if ($ancestor.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked owner or ancestor' }
        $ancestor = $ancestor.Parent
        if (-not $ancestor) { throw 'Owner ancestry does not reach workspace' }
    }
    $children = @(Get-ChildItem -LiteralPath $target -Force -Recurse)
    if (@($children | Where-Object { ($_.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $_.Name -in @('.git', 'CMakeCache.txt') }).Count) { throw 'Linked entry, Git reference or native cache in owner' }
    $files = @($children | Where-Object { -not $_.PSIsContainer })
    $expected = @($entry.Value.PSObject.Properties)
    if ($files.Count -ne $expected.Count) { throw 'Owner inventory changed' }
    $bytes = 0L
    foreach ($file in $files) {
        $relative = [IO.Path]::GetRelativePath($target, $file.FullName).Replace('\', '/')
        $record = $entry.Value.PSObject.Properties[$relative]
        if (-not $record -or $record.Value.bytes -ne $file.Length) { throw "Changed file: $relative" }
        if ((Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -ne $record.Value.sha256) { throw "Changed file: $relative" }
        $bytes += $file.Length
    }
    $plans += @{ root = $entry.Name; target = $target; files = $files; children = $children; bytes = $bytes }
}
# All three owners are admitted before deletion. No recursive delete or source move.
$retired = @()
foreach ($plan in $plans) {
    foreach ($file in $plan.files) { Remove-Item -LiteralPath $file.FullName -Force }
    foreach ($directory in @($plan.children | Where-Object PSIsContainer | Sort-Object { $_.FullName.Length } -Descending)) { [IO.Directory]::Delete($directory.FullName) }
    [IO.Directory]::Delete($plan.target)
    $retired += @{ root = $plan.root; files = $plan.files.Count; logicalBytes = $plan.bytes; absent = -not (Test-Path -LiteralPath $plan.target) }
}
@{
    retired = $retired
    archiveBytes = (Get-Item -LiteralPath (Join-Path $PSScriptRoot 'evidence.tar.xz')).Length
    freeCBytes = (Get-PSDrive C).Free
    retained = @('Current CMake trees and Java host caches', 'ground-host-contact-reference', 'historical-reserved-20261028')
    scope = 'Logical files; obsolete generated publications and closed scratch only. No VHD compaction or installed-SDK-size claim.'
} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json') -Encoding utf8NoBOM
$retired | ConvertTo-Json -Compress
