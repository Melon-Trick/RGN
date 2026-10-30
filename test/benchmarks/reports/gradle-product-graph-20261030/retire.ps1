$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../../../..')).Path
$inventory = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'retire-input.json') -Raw | ConvertFrom-Json
$allowed = @('build/gradle-facade-20261030', 'bindings/java/.gradle')
python -B (Join-Path $PSScriptRoot 'verify.py') --check-source
if ($LASTEXITCODE) { throw 'Retained evidence/source verification failed' }
$tracked = @(git -C $workspace ls-files -- $allowed)
if ($LASTEXITCODE -or $tracked.Count) { throw 'A retirement target contains tracked files' }
$plans = @()
foreach ($entry in $inventory.roots.PSObject.Properties) {
    if ($entry.Name -notin $allowed) { throw 'Unexpected retirement owner' }
    $target = [IO.Path]::GetFullPath((Join-Path $workspace $entry.Name))
    if (-not $target.StartsWith($workspace + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Retirement target escapes workspace'
    }
    $root = Get-Item -LiteralPath $target -Force
    if (($root.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0) { throw 'Linked owner' }
    $children = @(Get-ChildItem -LiteralPath $target -Force -Recurse)
    if (@($children | Where-Object { ($_.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0 -or $_.Name -eq '.git' }).Count) {
        throw 'Linked entry or Git reference inside owner'
    }
    $files = @($children | Where-Object { -not $_.PSIsContainer })
    $expected = @($entry.Value.PSObject.Properties)
    if ($files.Count -ne $expected.Count) { throw 'Owner inventory changed' }
    $bytes = 0L
    foreach ($file in $files) {
        $relative = [IO.Path]::GetRelativePath($target, $file.FullName).Replace('\', '/')
        $record = $entry.Value.PSObject.Properties[$relative]
        if (-not $record -or $record.Value.bytes -ne $file.Length) { throw "Unexpected/changed file: $relative" }
        $digest = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
        if ($digest -ne $record.Value.sha256) { throw "Changed file: $relative" }
        $bytes += $file.Length
    }
    $plans += @{ name = $entry.Name; target = $target; files = $files; children = $children; bytes = $bytes }
}
# Both owners are checked in full before deleting any file. No recursive delete,
# path evaluation, source/reference tree or global dependency cache is involved.
$retired = @()
foreach ($plan in $plans) {
    foreach ($file in $plan.files) { Remove-Item -LiteralPath $file.FullName -Force }
    foreach ($directory in @($plan.children | Where-Object PSIsContainer | Sort-Object { $_.FullName.Length } -Descending)) {
        [IO.Directory]::Delete($directory.FullName)
    }
    [IO.Directory]::Delete($plan.target)
    $retired += @{ root = $plan.name; files = $plan.files.Count; logicalBytes = $plan.bytes; absent = -not (Test-Path -LiteralPath $plan.target) }
}
$metadata = @()
foreach ($name in @('.gradle', 'buildSrc/build', 'buildSrc/.gradle')) {
    $files = @(Get-ChildItem -LiteralPath (Join-Path $workspace $name) -File -Recurse -Force)
    $metadata += @{ root = $name; files = $files.Count; logicalBytes = ($files | Measure-Object Length -Sum).Sum }
}
@{
    retired = $retired
    retainedGradleMetadata = $metadata
    archiveBytes = (Get-Item -LiteralPath (Join-Path $PSScriptRoot 'evidence.tar.xz')).Length
    freeCBytes = (Get-PSDrive C).Free
    linuxScratch = $inventory.linuxScratch
    scope = 'Logical files only; native trees, current Java outputs and reference artifacts retained; no VHD/SDK-size claim.'
} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json') -Encoding utf8NoBOM
Write-Output ($retired | ConvertTo-Json -Compress)
