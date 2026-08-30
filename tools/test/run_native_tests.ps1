[CmdletBinding()]
param(
    [switch]$SkipConfigure,
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$preset = "native-windows-dev"
$buildDirectory = Join-Path $repositoryRoot "build\Windows\native-dev"

function Resolve-ClionToolchain {
    $jetBrainsRoot = Join-Path $env:ProgramFiles "JetBrains"
    if (-not (Test-Path $jetBrainsRoot)) {
        return $null
    }

    $clion = Get-ChildItem $jetBrainsRoot -Directory -Filter "CLion *" |
        Sort-Object Name -Descending |
        Select-Object -First 1
    if (-not $clion) {
        return $null
    }

    $cmakeDirectory = Join-Path $clion.FullName "bin\cmake\win\x64\bin"
    $mingwDirectory = Join-Path $clion.FullName "bin\mingw\bin"
    $ninjaDirectory = Join-Path $clion.FullName "bin\ninja\win\x64"
    $cmake = Join-Path $cmakeDirectory "cmake.exe"
    $ctest = Join-Path $cmakeDirectory "ctest.exe"
    $cCompiler = Join-Path $mingwDirectory "gcc.exe"
    $cxxCompiler = Join-Path $mingwDirectory "g++.exe"

    foreach ($tool in @($cmake, $ctest, $cCompiler, $cxxCompiler)) {
        if (-not (Test-Path $tool)) {
            return $null
        }
    }

    return [pscustomobject]@{
        CMake = $cmake
        CTest = $ctest
        CCompiler = $cCompiler
        CxxCompiler = $cxxCompiler
        RuntimePath = "$ninjaDirectory;$mingwDirectory"
    }
}

$toolchain = Resolve-ClionToolchain
if ($toolchain) {
    $cmake = $toolchain.CMake
    $ctest = $toolchain.CTest
    $env:Path = "$($toolchain.RuntimePath);$env:Path"
    $configureArguments = @(
        "--preset", $preset,
        "-G", "Ninja",
        "-DCMAKE_C_COMPILER=$($toolchain.CCompiler)",
        "-DCMAKE_CXX_COMPILER=$($toolchain.CxxCompiler)"
    )
    Write-Host "Using the CLion MinGW toolchain."
} else {
    $cmakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue
    $ctestCommand = Get-Command ctest.exe -ErrorAction SilentlyContinue
    if (-not $cmakeCommand -or -not $ctestCommand) {
        throw "CMake/CTest are not in PATH and no complete CLion toolchain was found."
    }
    $cmake = $cmakeCommand.Source
    $ctest = $ctestCommand.Source
    $configureArguments = @("--preset", $preset)
    Write-Host "Using the system CMake toolchain."
}

function Invoke-Checked {
    param(
        [Parameter(Mandatory)] [string]$Executable,
        [Parameter(Mandatory)] [string[]]$Arguments,
        [Parameter(Mandatory)] [string]$FailureMessage
    )

    & $Executable @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw $FailureMessage
    }
}

Push-Location $repositoryRoot
try {
    if (-not $SkipConfigure) {
        Invoke-Checked $cmake $configureArguments "CMake configuration failed."
    }
    if (-not $SkipBuild) {
        Invoke-Checked $cmake @("--build", "--preset", $preset, "--parallel") `
            "Native build failed."
    }

    $cache = Join-Path $buildDirectory "CMakeCache.txt"
    if (-not (Test-Path $cache)) {
        throw "The Windows native build tree does not exist: $buildDirectory"
    }
    $usesMinGw = Select-String -Path $cache -Quiet `
        -Pattern '^CMAKE_(C|CXX)_COMPILER:[^=]+=.*[\\/]mingw[\\/]'

    if (-not $usesMinGw) {
        Invoke-Checked $ctest @(
            "--test-dir", $buildDirectory,
            "--output-on-failure"
        ) "Native tests failed."
        return
    }

    # Some Windows/MinGW combinations can retain a loader wait between two
    # children of one CTest process. A fresh process per test also guarantees
    # that one failed runtime environment cannot block the complete suite.
    $catalogText = & $ctest --test-dir $buildDirectory --show-only=json-v1 |
        Out-String
    if ($LASTEXITCODE -ne 0) {
        throw "CTest could not enumerate the native test suite."
    }
    $catalog = $catalogText | ConvertFrom-Json
    $testCount = @($catalog.tests).Count
    if ($testCount -eq 0) {
        throw "CTest did not discover any native test."
    }

    Write-Host "Running $testCount isolated MinGW tests..."
    for ($index = 1; $index -le $testCount; ++$index) {
        $testName = $catalog.tests[$index - 1].name
        Write-Host "[$index/$testCount] $testName"
        Invoke-Checked $ctest @(
            "--test-dir", $buildDirectory,
            "--output-on-failure",
            "-I", "$index,$index"
        ) "Native test failed: $testName"
    }

    Write-Host "All $testCount native tests passed."
} finally {
    Pop-Location
}
