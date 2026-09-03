[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$repositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

$clangTidy = Get-Command clang-tidy.exe -ErrorAction SilentlyContinue
$cmake = Get-Command cmake.exe -ErrorAction SilentlyContinue
$cCompiler = $null
$cxxCompiler = $null

if (-not $clangTidy -or -not $cmake) {
    $jetBrainsRoot = Join-Path $env:ProgramFiles "JetBrains"
    $clion = Get-ChildItem $jetBrainsRoot -Directory -Filter "CLion *" |
        Sort-Object Name -Descending |
        Select-Object -First 1
    if (-not $clion) {
        throw "clang-tidy is not in PATH and no CLion installation was found."
    }

    $clangTidyPath = Join-Path $clion.FullName `
        "bin\clang\win\x64\bin\clang-tidy.exe"
    $cmakePath = Join-Path $clion.FullName "bin\cmake\win\x64\bin\cmake.exe"
    $ninjaDirectory = Join-Path $clion.FullName "bin\ninja\win\x64"
    $mingwDirectory = Join-Path $clion.FullName "bin\mingw\bin"

    if (-not (Test-Path $clangTidyPath) -or -not (Test-Path $cmakePath)) {
        throw "The CLion LLVM or CMake tools could not be located."
    }

    $clangTidy = Get-Item $clangTidyPath
    $cmake = Get-Item $cmakePath
    $cCompiler = Join-Path $mingwDirectory "gcc.exe"
    $cxxCompiler = Join-Path $mingwDirectory "g++.exe"
    $env:Path = "$ninjaDirectory;$mingwDirectory;$env:Path"
}

$clangTidyPath = $clangTidy.Source
if (-not $clangTidyPath) {
    $clangTidyPath = $clangTidy.FullName
}
$cmakePath = $cmake.Source
if (-not $cmakePath) {
    $cmakePath = $cmake.FullName
}

$configureArguments = @(
    "--preset", "lint",
    "-DBEYONDTHESTARS_CLANG_TIDY_EXECUTABLE=$clangTidyPath"
)
if ($cCompiler -and $cxxCompiler) {
    $configureArguments += "-G"
    $configureArguments += "Ninja"
    $configureArguments += "-DCMAKE_C_COMPILER=$cCompiler"
    $configureArguments += "-DCMAKE_CXX_COMPILER=$cxxCompiler"
}

Push-Location $repositoryRoot
try {
    & $cmakePath @configureArguments
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configuration failed."
    }

    $buildDirectory = Join-Path $repositoryRoot "build\Windows\lint"
    $compileDatabase = Join-Path $buildDirectory "compile_commands.json"
    if (-not (Test-Path $compileDatabase)) {
        throw "CMake did not generate a compilation database."
    }

    $ownedSourcePattern = [regex]::new(
        "[\\/](native[\\/](src|tests|benchmarks|tools)|" +
        "test[\\/](lab|benchmarks)[\\/]src|tools[\\/]rerun[\\/]src)[\\/]",
        [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
    $externalSourcePattern = [regex]::new(
        "[\\/]native[\\/]src[\\/]navigation[\\/]" +
        "(avoidance[\\/]reciprocal|ground[\\/](build|query))[\\/]",
        [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)

    $compileCommands = @(Get-Content $compileDatabase -Raw | ConvertFrom-Json)
    $sources = $compileCommands |
        ForEach-Object { $_.file } |
        Where-Object {
            $ownedSourcePattern.IsMatch($_) -and
            -not $externalSourcePattern.IsMatch($_)
        } |
        Sort-Object -Unique

    if ($sources.Count -eq 0) {
        throw "No first-party C++ source was found in the compilation database."
    }

    # CMake adds this GCC-only flag when MinGW targets use hidden visibility.
    # clang-tidy uses Clang's driver, so analyze through a normalized copy while
    # preserving each entry's original working directory and include paths.
    $tidyDatabaseDirectory = Join-Path $buildDirectory "clang-tidy-database"
    New-Item -ItemType Directory -Path $tidyDatabaseDirectory -Force | Out-Null
    foreach ($entry in $compileCommands) {
        $commandProperty = $entry.PSObject.Properties['command']
        if ($null -ne $commandProperty) {
            $commandProperty.Value = $commandProperty.Value -replace `
                '(?<!\S)-fno-keep-inline-dllexport(?!\S)', ''
        }
        $argumentsProperty = $entry.PSObject.Properties['arguments']
        if ($null -ne $argumentsProperty) {
            $argumentsProperty.Value = @($argumentsProperty.Value | Where-Object {
                $_ -ne '-fno-keep-inline-dllexport'
            })
        }
    }
    $tidyCompileDatabase = Join-Path $tidyDatabaseDirectory "compile_commands.json"
    $compileCommands | ConvertTo-Json -Depth 8 | Set-Content `
        -Path $tidyCompileDatabase -Encoding utf8

    Write-Host "Analyzing $($sources.Count) first-party C++ translation units..."
    $windowsArchitectureArgument = if ($env:OS -eq "Windows_NT") {
        "--extra-arg-before=-D_AMD64_=1"
    } else {
        $null
    }
    if ($PSVersionTable.PSVersion.Major -ge 7) {
        $results = $sources | ForEach-Object -Parallel {
            $driverMode = if ([IO.Path]::GetExtension($_) -eq ".c") {
                "--extra-arg-before=--driver-mode=gcc"
            } else {
                "--extra-arg-before=--driver-mode=g++"
            }
            $tidyArguments = @(
                $_,
                "-p", $using:tidyDatabaseDirectory,
                "--config-file=$using:repositoryRoot\.clang-tidy",
                $driverMode,
                "--quiet"
            )
            if ($using:windowsArchitectureArgument) {
                $tidyArguments += $using:windowsArchitectureArgument
            }
            $diagnostics = & $using:clangTidyPath @tidyArguments 2>&1 | Out-String
            [pscustomobject]@{
                Source = $_
                ExitCode = $LASTEXITCODE
                Diagnostics = $diagnostics.Trim()
            }
        } -ThrottleLimit ([Math]::Max(2, [Math]::Min(8,
            [Environment]::ProcessorCount)))
    } else {
        Write-Host "PowerShell 5 detected; running sequential analysis."
        $results = foreach ($source in $sources) {
            $driverMode = if ([IO.Path]::GetExtension($source) -eq ".c") {
                "--extra-arg-before=--driver-mode=gcc"
            } else {
                "--extra-arg-before=--driver-mode=g++"
            }
            $tidyArguments = @(
                $source,
                "-p", $tidyDatabaseDirectory,
                "--config-file=$repositoryRoot\.clang-tidy",
                $driverMode,
                "--quiet"
            )
            if ($windowsArchitectureArgument) {
                $tidyArguments += $windowsArchitectureArgument
            }
            $diagnostics = & $clangTidyPath @tidyArguments 2>&1 | Out-String
            [pscustomobject]@{
                Source = $source
                ExitCode = $LASTEXITCODE
                Diagnostics = $diagnostics.Trim()
            }
        }
    }

    $failures = @($results | Where-Object { $_.ExitCode -ne 0 })
    $reportPath = Join-Path $buildDirectory "clang-tidy-report.txt"
    $report = $failures | ForEach-Object {
        "$($_.Source)`n$($_.Diagnostics)`n"
    }
    Set-Content -Path $reportPath -Value $report -Encoding utf8

    $checkCounts = $failures.Diagnostics |
        Select-String -AllMatches `
            '\[([a-z][a-z0-9-]+(?:\.[A-Za-z0-9]+)?)(?:,-warnings-as-errors)?\]\s*$' |
        ForEach-Object { $_.Matches } |
        ForEach-Object { $_.Groups[1].Value } |
        Group-Object |
        Sort-Object Count -Descending
    if ($checkCounts) {
        Write-Host "`nDiagnostics by check:"
        $checkCounts | Format-Table Count, Name -AutoSize
    }

    if ($failures.Count -ne 0) {
        Write-Host "Full report: $reportPath"
        throw "clang-tidy failed for $($failures.Count) translation unit(s)."
    }

    Write-Host "clang-tidy passed for all $($sources.Count) translation units."
} finally {
    Pop-Location
}
