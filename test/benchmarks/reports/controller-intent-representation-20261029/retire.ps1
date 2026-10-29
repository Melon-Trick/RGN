$ErrorActionPreference = 'Stop'
$report = $PSScriptRoot
$workspace = (Resolve-Path -LiteralPath (Join-Path $report '../../../..')).Path
Set-Location -LiteralPath $workspace
python -X utf8 (Join-Path $report 'verify.py') --check-source
if ($LASTEXITCODE -ne 0) { throw 'Evidence verification failed; nothing retired' }
$owner = Join-Path $workspace 'build/controller-junction-response-20261029'
$buildRoot = (Resolve-Path -LiteralPath (Join-Path $workspace 'build')).Path
$resolvedOwner = (Resolve-Path -LiteralPath $owner).Path
if (-not $resolvedOwner.StartsWith($buildRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Owner is outside the workspace build directory'
}
if ($resolvedOwner -ne $owner) { throw 'Unexpected resolved owner' }
$planPath = Join-Path $report 'retirement-plan.json'
@'
from pathlib import Path
import hashlib,io,json,lzma,tarfile
root=Path.cwd();report=root/'test/benchmarks/reports/controller-intent-representation-20261029'
q=json.loads((report/'qualification.json').read_text());owner=root/'build/controller-junction-response-20261029'
with tarfile.open(fileobj=io.BytesIO(lzma.decompress((report/'evidence.tar.xz').read_bytes())),mode='r:') as a:
 manifest=json.load(a.extractfile('MANIFEST.json'));files=[];total=0
 for p in owner.rglob('*'):
  if not p.is_file(): continue
  key='owner/'+p.relative_to(owner).as_posix()
  expected=q['generated_not_archived'].get(key,manifest.get(key));assert expected is not None,key
  data=p.read_bytes();assert len(data)==expected['bytes'] and hashlib.sha256(data).hexdigest()==expected['sha256'],key
  files.append({'path':p.relative_to(root).as_posix(),**expected});total+=len(data)
 assert len(files)==q['owner_files'] and total==q['owner_bytes']
 for name,value in q['cache_files'].items():
  assert manifest[value['archive_name']]['sha256']==value['sha256']
  data=(root/name).read_bytes();assert len(data)==value['bytes'] and hashlib.sha256(data).hexdigest()==value['sha256']
  files.append({'path':name,**value})
 (report/'retirement-plan.json').write_text(json.dumps({'files':files,'owner_bytes':total,'owner_files':q['owner_files']},indent=2)+'\n')
'@ | python -X utf8 -
if ($LASTEXITCODE -ne 0) { throw 'Ownership inventory failed; nothing retired' }
$plan = Get-Content -LiteralPath $planPath -Raw | ConvertFrom-Json
$cacheRoots = @(
    (Join-Path $buildRoot 'Windows/editor/tools/editor/route-trace-contracts'),
    (Join-Path $buildRoot 'Windows/editor/test/lab/ground-physics-contracts'),
    (Join-Path $buildRoot 'Windows/editor/test/lab/artifacts/procedural_hills')
)
$allowedRoots = @($resolvedOwner) + $cacheRoots
function Assert-OwnedPath([string]$path) {
    $absolute = [IO.Path]::GetFullPath($path)
    $inside = $false
    foreach ($boundary in $allowedRoots) {
        if ($absolute -eq $boundary -or $absolute.StartsWith($boundary + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
            $inside = $true
        }
    }
    if (-not $inside) { throw "Unowned target: $absolute" }
    $cursor = $absolute
    while ($cursor -and $cursor.Length -ge $buildRoot.Length) {
        if (Test-Path -LiteralPath $cursor) {
            $item = Get-Item -LiteralPath $cursor -Force
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Reparse point: $cursor" }
        }
        if ($cursor -eq $buildRoot) { break }
        $cursor = [IO.Path]::GetDirectoryName($cursor)
    }
    return $absolute
}
foreach ($entry in $plan.files) {
    $absolute = Assert-OwnedPath (Join-Path $workspace $entry.path)
    $item = Get-Item -LiteralPath $absolute -Force
    if ($item.Length -ne $entry.bytes -or (Get-FileHash -LiteralPath $absolute -Algorithm SHA256).Hash.ToLowerInvariant() -ne $entry.sha256) {
        throw "Changed target: $absolute"
    }
}
$before = (Get-PSDrive -Name C).Free
foreach ($entry in $plan.files) {
    $absolute = Assert-OwnedPath (Join-Path $workspace $entry.path)
    Remove-Item -LiteralPath $absolute -Force
}
# Every file was individually archived or inventoried above. Remove directories
# only when empty, deepest first; never recursively erase an unexpected file.
foreach ($boundary in $allowedRoots) {
    if (-not (Test-Path -LiteralPath $boundary)) { continue }
    $directories = @(Get-ChildItem -LiteralPath $boundary -Directory -Recurse -Force | Sort-Object { $_.FullName.Length } -Descending)
    foreach ($directory in $directories) {
        $absolute = Assert-OwnedPath $directory.FullName
        if (@(Get-ChildItem -LiteralPath $absolute -Force).Count -eq 0) { Remove-Item -LiteralPath $absolute -Force }
    }
    $absolute = Assert-OwnedPath $boundary
    if (@(Get-ChildItem -LiteralPath $absolute -Force).Count -eq 0) { Remove-Item -LiteralPath $absolute -Force }
}
if (Test-Path -LiteralPath $owner) { throw 'Unexpected owner contents retained; inspect before continuing' }
$q = Get-Content -LiteralPath (Join-Path $report 'qualification.json') -Raw | ConvertFrom-Json
$logical = ($plan.files | Measure-Object -Property bytes -Sum).Sum
[ordered]@{
    retired_files = $plan.files.Count
    retired_logical_bytes = $logical
    retired_owner_bytes = $plan.owner_bytes
    retained_archive_bytes = $q.archive_bytes
    free_C_before = $before
    free_C_after = (Get-PSDrive -Name C).Free
    scope = 'Closed unit owner and three archived generated output folders only; configured builds and physical/historical references retained. Logical bytes do not imply VHD compaction.'
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $report 'storage.json') -Encoding utf8NoBOM
Remove-Item -LiteralPath $planPath -Force
Write-Output "Retired $logical logical bytes after archive/source verification."
