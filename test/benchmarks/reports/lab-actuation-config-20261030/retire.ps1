$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path (Join-Path $PSScriptRoot '../../../..')).Path
$qualification = Get-Content -Raw -LiteralPath (Join-Path $PSScriptRoot 'qualification.json') | ConvertFrom-Json
& python -B -X utf8 (Join-Path $PSScriptRoot 'verify.py') --check-source
if ($LASTEXITCODE -ne 0) { throw 'Retained evidence verification failed' }
$owner = Join-Path $workspace 'build/lab-actuation-config-20261030'
$roots = @($owner,
    (Join-Path $workspace 'build/Windows/editor/test/lab/ground-physics-contracts'),
    (Join-Path $workspace 'build/Windows/editor/test/lab/artifacts/procedural_hills'),
    (Join-Path $workspace 'build/Windows/editor/test/lab/physics-admission-contracts'))
foreach ($target in $roots) {
    $absolute = [IO.Path]::GetFullPath($target)
    if (-not $absolute.StartsWith($workspace + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Retirement escaped workspace'
    }
    if ((Get-Item -LiteralPath $absolute).Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw 'Retirement root is a reparse point'
    }
}
$expected = @{}
$manifestText = & python -B -c "import tarfile,json; t=tarfile.open(r'$PSScriptRoot/evidence.tar.xz'); print(t.extractfile('MANIFEST.json').read().decode())"
if ($LASTEXITCODE -ne 0) { throw 'Manifest read failed' }
$manifest = ($manifestText -join "`n") | ConvertFrom-Json
foreach ($property in $manifest.PSObject.Properties) {
    if ($property.Name.StartsWith('owner/')) {
        $expected[(Join-Path $owner $property.Name.Substring(6))] = $property.Value
    }
}
foreach ($property in $qualification.generated_not_archived.PSObject.Properties) {
    $expected[(Join-Path $owner $property.Name.Substring(6))] = $property.Value
}
foreach ($property in $qualification.cache_files.PSObject.Properties) {
    $expected[(Join-Path $workspace $property.Name)] = $property.Value
}
$files = @($roots | ForEach-Object { Get-ChildItem -LiteralPath $_ -Recurse -File -Force })
foreach ($target in $roots) {
    foreach ($directory in (Get-ChildItem -LiteralPath $target -Recurse -Directory -Force)) {
        if ($directory.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Nested reparse point in retirement input' }
    }
}
$bytes = 0L
foreach ($file in $files) {
    $cursor = $file
    while ($cursor.FullName -ne $workspace) {
        if ($cursor.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Reparse point in retirement input' }
        $cursor = if ($cursor -is [IO.DirectoryInfo]) { $cursor.Parent } else { $cursor.Directory }
        if ($null -eq $cursor) { throw 'File escaped verified workspace' }
    }
    $record = $expected[$file.FullName]
    if ($null -eq $record -or $file.Length -ne $record.bytes -or
        (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -ne $record.sha256) {
        throw "Unretained or changed retirement input: $($file.FullName)"
    }
    $bytes += $file.Length
}
$freeBefore = [long](& python -B -c 'import shutil,sys; print(shutil.disk_usage(sys.argv[1]).free)' $workspace)
if ($LASTEXITCODE -ne 0) { throw 'Free space observation failed' }
foreach ($file in $files) { Remove-Item -LiteralPath $file.FullName }
foreach ($target in $roots) {
    $directories = @(Get-ChildItem -LiteralPath $target -Recurse -Directory -Force | Sort-Object { $_.FullName.Length } -Descending)
    $directories += Get-Item -LiteralPath $target
    foreach ($directory in $directories) {
        if (@(Get-ChildItem -LiteralPath $directory.FullName -Force).Count -eq 0) {
            Remove-Item -LiteralPath $directory.FullName
        }
    }
}
[ordered]@{
    retired_files = $files.Count
    retired_logical_bytes = $bytes
    retained_archive_bytes = $qualification.archive_bytes
    free_C_before = $freeBefore
    free_C_after = [long](& python -B -c 'import shutil,sys; print(shutil.disk_usage(sys.argv[1]).free)' $workspace)
    scope = 'Closed owner and three owned test outputs only; verified archives/aliases retained; configured builds and references unchanged; no VHD compaction claim.'
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json') -Encoding utf8
Get-Content -LiteralPath (Join-Path $PSScriptRoot 'storage.json')
