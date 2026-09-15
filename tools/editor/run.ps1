[CmdletBinding(PositionalBinding = $false)]
param(
    [switch]$SkipBuild,
    [string]$BuildDirectory,
    [ValidateRange(1, 256)][int]$Jobs = 4,
    [Parameter(Position = 0, ValueFromRemainingArguments = $true)][string[]]$EditorArguments
)

$ErrorActionPreference = 'Stop'
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path

function Read-EditorBuildCache([string]$Directory) {
    $values = @{}
    $cachePath = Join-Path $Directory 'CMakeCache.txt'
    if (Test-Path -LiteralPath $cachePath -PathType Leaf) {
        foreach ($line in Get-Content -LiteralPath $cachePath) {
            if ($line -match '^([^/#][^:]*):[^=]+=(.*)$') { $values[$Matches[1]] = $Matches[2] }
        }
    }
    return $values
}

if (-not $BuildDirectory) {
    $BuildDirectory = Join-Path $repositoryRoot 'build\Windows\editor'
    # Reuse this checkout's enabled editor build when the dedicated tree does not exist.
    # Never discover validation worktrees recursively or override an explicit directory.
    if (-not (Test-Path -LiteralPath (Join-Path $BuildDirectory 'CMakeCache.txt'))) {
        foreach ($name in @('native-dev', 'ide-dev')) {
            $candidate = Join-Path $repositoryRoot "build\Windows\$name"
            $candidateCache = Read-EditorBuildCache $candidate
            if ($candidateCache['BEYONDTHESTARS_BUILD_EDITOR'] -eq 'ON' `
                -and $candidateCache['CMAKE_HOME_DIRECTORY'] `
                -and [IO.Path]::GetFullPath($candidateCache['CMAKE_HOME_DIRECTORY']) -eq $repositoryRoot) {
                $BuildDirectory = $candidate
                break
            }
        }
    }
}
$BuildDirectory = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($BuildDirectory)
$buildCache = Read-EditorBuildCache $BuildDirectory
$originalPath = $env:Path

try {
    if (-not $SkipBuild) {
        $configureArguments = @('--preset', 'editor', '-B', $BuildDirectory)
        $localTools = Join-Path $repositoryRoot 'build\toolchains\editor-build-tools'
        foreach ($directory in @('cmake\data\bin', 'bin', 'ninja\data\bin')) {
            $candidate = Join-Path $localTools $directory
            if (Test-Path -LiteralPath $candidate -PathType Container) { $env:Path = "$candidate;$env:Path" }
        }
        $cmakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue
        $cmake = if ($cmakeCommand) { $cmakeCommand.Source } else { $buildCache['CMAKE_COMMAND'] }
        # The package's data executable is standalone; its bin entry may require Python on PATH.
        $localCmake = Join-Path $localTools 'cmake\data\bin\cmake.exe'
        if (Test-Path -LiteralPath $localCmake -PathType Leaf) { $cmake = $localCmake }
        # Windows exposes the native architecture even to an emulated shell.
        # Do not depend on RuntimeInformation's availability in the host's .NET runtime.
        $architecture = if ($env:PROCESSOR_ARCHITEW6432) {
            $env:PROCESSOR_ARCHITEW6432
        } else { $env:PROCESSOR_ARCHITECTURE }
        $target = switch ($architecture) { 'ARM64' { 'aarch64' } 'AMD64' { 'x86_64' } 'x86' { 'i686' } }
        $localCompiler = $null
        if ($target) {
            $localCompiler = Get-ChildItem (Join-Path $repositoryRoot 'build\toolchains') `
                -Directory -Filter 'llvm-mingw-*' -ErrorAction SilentlyContinue |
                Sort-Object Name -Descending |
                ForEach-Object { Join-Path $_.FullName "bin\$target-w64-mingw32-clang++.exe" } |
                Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
        }
        $clion = Get-ChildItem (Join-Path $env:ProgramFiles 'JetBrains') `
            -Directory -Filter 'CLion *' -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending | Select-Object -First 1
        if ($clion) {
            $cmakeBin = Join-Path $clion.FullName 'bin\cmake\win\x64\bin'
            $ninjaBin = Join-Path $clion.FullName 'bin\ninja\win\x64'
            $compilerBin = Join-Path $clion.FullName 'bin\mingw\bin'
            $env:Path = "$cmakeBin;$ninjaBin;$compilerBin;$env:Path"
            if (-not $cmake) {
                $cmakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue
                if ($cmakeCommand) { $cmake = $cmakeCommand.Source }
            }
            # Preserve an existing generator/toolchain. Use the bundled compiler
            # for a fresh tree when no compiler was explicitly selected.
            if (-not (Test-Path -LiteralPath (Join-Path $buildDirectory 'CMakeCache.txt')) `
                -and -not $localCompiler -and -not $env:CC -and -not $env:CXX -and -not $env:CMAKE_GENERATOR `
                -and (Test-Path -LiteralPath (Join-Path $compilerBin 'g++.exe')) `
                -and (Test-Path -LiteralPath (Join-Path $ninjaBin 'ninja.exe'))) {
                $configureArguments += @('-G', 'Ninja',
                    "-DCMAKE_C_COMPILER=$compilerBin/gcc.exe",
                    "-DCMAKE_CXX_COMPILER=$compilerBin/g++.exe")
            }
        }
        if (-not $cmake -or -not (Test-Path -LiteralPath $cmake -PathType Leaf)) {
            throw 'CMake not found in PATH, the build cache, repository toolchains or CLion.'
        }
        if (-not $buildCache.Count -and $localCompiler -and -not $env:CC -and -not $env:CXX `
            -and -not $env:CMAKE_GENERATOR) {
            $ninja = Get-Command ninja.exe -ErrorAction SilentlyContinue
            if (-not $ninja) { throw 'Ninja is required for the repository LLVM-MinGW toolchain.' }
            $configureArguments += @('-G', 'Ninja', "-DCMAKE_MAKE_PROGRAM=$($ninja.Source)",
                "-DCMAKE_C_COMPILER=$($localCompiler.Replace('clang++.exe', 'clang.exe'))",
                "-DCMAKE_CXX_COMPILER=$localCompiler")
        }
        Push-Location $repositoryRoot
        try {
            if (-not (Test-Path -LiteralPath (Join-Path $BuildDirectory 'CMakeCache.txt'))) {
                & $cmake @configureArguments
                if ($LASTEXITCODE -ne 0) { throw 'Editor configuration failed.' }
            }
            & $cmake --build $buildDirectory --config Release `
                --target beyond-the-stars.editor --parallel $Jobs
            if ($LASTEXITCODE -ne 0) {
                throw 'Editor build failed. If the editor is open, close it before rebuilding, or use -SkipBuild.'
            }
        } finally { Pop-Location }
    }

    $editor = @(
        (Join-Path $buildDirectory 'tools\editor\Release\beyond-the-stars.editor.exe'),
        (Join-Path $buildDirectory 'tools\editor\beyond-the-stars.editor.exe')
    ) | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
    if (-not $editor) { throw 'Editor executable not found. Run without -SkipBuild.' }
    # A cached MinGW toolchain may live outside PATH; also support -SkipBuild.
    $buildCache = Read-EditorBuildCache $BuildDirectory
    if ($buildCache['CMAKE_CXX_COMPILER']) {
        $env:Path = "$(Split-Path $buildCache['CMAKE_CXX_COMPILER']);$env:Path"
    }
    & $editor @EditorArguments | Out-Host
    $editorExitCode = $LASTEXITCODE
} catch {
    throw "Editor launcher failed at line $($_.InvocationInfo.ScriptLineNumber): $($_.Exception.Message)"
} finally { $env:Path = $originalPath }
exit $editorExitCode
