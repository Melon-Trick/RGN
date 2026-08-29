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

& $Executable --catalog (Join-Path $PSScriptRoot 'catalogs\avoidance_smoke.json') `
    --output (Join-Path $OutputDirectory 'avoidance_smoke.json')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $Executable --catalog (Join-Path $PSScriptRoot 'catalogs\avoidance_stress.json') `
    --output (Join-Path $OutputDirectory 'avoidance_stress.json')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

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
$Benchmarks = @(
    'clearance', 'registry-pipeline', 'navigation-pipeline',
    'kinematic-pathfinding', 'runtime-scalability', 'world-state',
    'snapshot-cow', 'production-runtime', 'volume-query',
    'surface-navigation', 'multi-domain', 'trajectory', 'advanced-runtime'
)
foreach ($Benchmark in $Benchmarks) {
    $Name = "beyond-the-stars.$Benchmark-benchmark"
    $ExecutablePath = Join-Path $NativeBuildDirectory "native\benchmarks\Release\$Name.exe"
    if (-not (Test-Path $ExecutablePath)) {
        $ExecutablePath = Join-Path $NativeBuildDirectory "native\benchmarks\$Name.exe"
    }
    & $ExecutablePath | Set-Content -Encoding utf8NoBOM `
        (Join-Path $NativeOutput "$Benchmark.txt")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
