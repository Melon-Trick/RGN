param(
    [string]$BuildDirectory,
    [string]$OutputDirectory,
    [string]$NativeBuildDirectory
)

$ErrorActionPreference = 'Stop'
$RepositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
if (-not $BuildDirectory) { $BuildDirectory = Join-Path $RepositoryRoot 'build\lab' }
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $PSScriptRoot 'results' }
if (-not $NativeBuildDirectory) { $NativeBuildDirectory = Join-Path $RepositoryRoot 'build\benchmarks' }
$Executable = Join-Path $BuildDirectory 'test\benchmarks\beyond-the-stars.avoidance-benchmarks.exe'
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null

Get-ChildItem (Join-Path $PSScriptRoot 'catalogs') -File -Filter '*.json' |
    Sort-Object Name |
    ForEach-Object {
        & $Executable --catalog $_.FullName `
            --output (Join-Path $OutputDirectory "$($_.BaseName).json")
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

& cmake -S $RepositoryRoot -B $NativeBuildDirectory `
    -DCMAKE_BUILD_TYPE=Release `
    -DBEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS=ON `
    -DBEYONDTHESTARS_NATIVE_BUILD_TESTS=OFF `
    -DBEYONDTHESTARS_NATIVE_BUILD_TOOLS=OFF `
    -DBEYONDTHESTARS_NATIVE_INSTALL=OFF
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& cmake --build $NativeBuildDirectory --config Release --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$NativeOutput = Join-Path $OutputDirectory 'native'
New-Item -ItemType Directory -Force -Path $NativeOutput | Out-Null
$Manifest = Join-Path $NativeBuildDirectory `
    'native\benchmarks\benchmark-manifest-Release.txt'
if (-not (Test-Path -LiteralPath $Manifest)) {
    throw "Native benchmark manifest is missing: $Manifest"
}
foreach ($Entry in Get-Content -LiteralPath $Manifest) {
    if (-not $Entry) { continue }
    $Parts = $Entry.Split('|', 2)
    if ($Parts.Count -ne 2) {
        throw "Invalid native benchmark manifest entry: $Entry"
    }
    $Benchmark = $Parts[0]
    $ExecutablePath = $Parts[1]
    if (-not (Test-Path -LiteralPath $ExecutablePath)) {
        throw "Native benchmark executable is missing: $ExecutablePath"
    }
    $BaselinePath = Join-Path $PSScriptRoot "baselines\native\$Benchmark.txt"
    if (-not (Test-Path -LiteralPath $BaselinePath)) {
        throw "Reviewed native benchmark baseline is missing: $BaselinePath"
    }
    $ResultPath = Join-Path $NativeOutput "$Benchmark.txt"
    & $ExecutablePath | Set-Content -Encoding utf8NoBOM `
        $ResultPath
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $BaselineKeys = @(Get-Content -LiteralPath $BaselinePath |
        ForEach-Object { ($_ -split '=', 2)[0] })
    $ResultKeys = @(Get-Content -LiteralPath $ResultPath |
        ForEach-Object { ($_ -split '=', 2)[0] })
    if (Compare-Object $BaselineKeys $ResultKeys) {
        throw "Native benchmark output schema changed: $Benchmark"
    }
}
