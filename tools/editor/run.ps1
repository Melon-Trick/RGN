[CmdletBinding(PositionalBinding = $false)]
param(
    [switch]$SkipBuild,
    [string]$BuildDirectory,
    [ValidateRange(1, 256)][int]$Jobs = 4,
    [Parameter(Position = 0, ValueFromRemainingArguments = $true)][string[]]$EditorArguments
)

$ErrorActionPreference = 'Stop'
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
if (-not $BuildDirectory) { $BuildDirectory = Join-Path $repositoryRoot 'build\Windows\editor' }
$BuildDirectory = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($BuildDirectory)
$originalPath = $env:Path

try {
    if (-not $SkipBuild) {
        $configureArguments = @('--preset', 'editor', '-B', $BuildDirectory)
        $cmakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue
        $clion = Get-ChildItem (Join-Path $env:ProgramFiles 'JetBrains') `
            -Directory -Filter 'CLion *' -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending | Select-Object -First 1
        if ($clion) {
            $cmakeBin = Join-Path $clion.FullName 'bin\cmake\win\x64\bin'
            $ninjaBin = Join-Path $clion.FullName 'bin\ninja\win\x64'
            $compilerBin = Join-Path $clion.FullName 'bin\mingw\bin'
            $env:Path = "$cmakeBin;$ninjaBin;$compilerBin;$env:Path"
            if (-not $cmakeCommand) { $cmakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue }
            # Preserve an existing generator/toolchain. Use the bundled compiler
            # for a fresh tree when no compiler was explicitly selected.
            if (-not (Test-Path -LiteralPath (Join-Path $buildDirectory 'CMakeCache.txt')) `
                -and -not $env:CC -and -not $env:CXX -and -not $env:CMAKE_GENERATOR `
                -and (Test-Path -LiteralPath (Join-Path $compilerBin 'g++.exe')) `
                -and (Test-Path -LiteralPath (Join-Path $ninjaBin 'ninja.exe'))) {
                $configureArguments += @('-G', 'Ninja',
                    "-DCMAKE_C_COMPILER=$compilerBin/gcc.exe",
                    "-DCMAKE_CXX_COMPILER=$compilerBin/g++.exe")
            }
        }
        if (-not $cmakeCommand) { throw 'CMake is required (in PATH or bundled with CLion).' }
        Push-Location $repositoryRoot
        try {
            if (-not (Test-Path -LiteralPath (Join-Path $BuildDirectory 'CMakeCache.txt'))) {
                & $cmakeCommand.Source @configureArguments
                if ($LASTEXITCODE -ne 0) { throw 'Editor configuration failed.' }
            }
            & $cmakeCommand.Source --build $buildDirectory --config Release `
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
    $cache = Join-Path $buildDirectory 'CMakeCache.txt'
    if (Test-Path -LiteralPath $cache) {
        $compiler = Select-String -LiteralPath $cache -Pattern '^CMAKE_CXX_COMPILER:[^=]+=(.+)$' |
            Select-Object -First 1
        if ($compiler) { $env:Path = "$(Split-Path $compiler.Matches[0].Groups[1].Value);$env:Path" }
    }
    & $editor @EditorArguments | Out-Host
    $editorExitCode = $LASTEXITCODE
} finally { $env:Path = $originalPath }
exit $editorExitCode
