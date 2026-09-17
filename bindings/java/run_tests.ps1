[CmdletBinding()]
param(
    [string]$NativeLibrary,
    [string]$AbiLayoutTool,
    [string]$OutputRoot,
    [switch]$SkipNativeBuild
)

$ErrorActionPreference = 'Stop'
$bindingRoot = $PSScriptRoot
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $bindingRoot '..\..')).Path
if (-not $OutputRoot) {
    $OutputRoot = Join-Path $bindingRoot 'build\manual'
}
$outputRoot = [IO.Path]::GetFullPath($OutputRoot)
# This runner owns only javac's main/test directories, never a native build or source tree.
# Validate the complete existing output before removing anything, including both child trees.
if (Test-Path -LiteralPath $outputRoot) {
    $rootItem = Get-Item -LiteralPath $outputRoot
    if (-not $rootItem.PSIsContainer -or ($rootItem.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'Java OutputRoot must be a normal directory dedicated to this runner.'
    }
    foreach ($item in Get-ChildItem -LiteralPath $outputRoot -Force) {
        if (-not $item.PSIsContainer -or $item.Name -notin @('main', 'test')) {
            throw 'Java OutputRoot contains unrelated files; use a dedicated Java test directory.'
        }
        $resolved = [IO.Path]::GetFullPath($item.FullName)
        if (-not $resolved.StartsWith($outputRoot.TrimEnd('\', '/') + [IO.Path]::DirectorySeparatorChar,
                [StringComparison]::OrdinalIgnoreCase)) {
            throw 'Java output directory escapes OutputRoot.'
        }
        $entries = @($item) + @(Get-ChildItem -LiteralPath $item.FullName -Recurse -Force)
        foreach ($entry in $entries) {
            if (($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
                (-not $entry.PSIsContainer -and $entry.Extension -ne '.class')) {
                throw 'Java OutputRoot contains non-javac content; refusing to clean it.'
            }
        }
    }
}
$mainOutput = Join-Path $outputRoot 'main'
$testOutput = Join-Path $outputRoot 'test'
$mingwRuntime = 'C:\Program Files\JetBrains\CLion 2025.3\bin\mingw\bin'
if (Test-Path -LiteralPath $mingwRuntime -PathType Container) {
    $env:Path = "$mingwRuntime$([IO.Path]::PathSeparator)$env:Path"
}

if (-not $NativeLibrary) {
    $names = @('beyond_the_stars_c.dll', 'libbeyond_the_stars_c.dll')
    $directories = @(
        'build\Windows\native-dev\native',
        'build\Windows\ide-dev\native',
        'build\Windows\native-minimal\native',
        'build\native-dev\native',
        'build\native-minimal\native'
    )
    foreach ($directory in $directories) {
        foreach ($name in $names) {
            $candidate = Join-Path $repositoryRoot (Join-Path $directory $name)
            if (Test-Path -LiteralPath $candidate -PathType Leaf) {
                $NativeLibrary = $candidate
                break
            }
        }
        if ($NativeLibrary) { break }
    }
    if (-not $NativeLibrary) {
        foreach ($directory in $directories) {
            $resolvedDirectory = Join-Path $repositoryRoot $directory
            if (-not (Test-Path -LiteralPath $resolvedDirectory -PathType Container)) { continue }
            $NativeLibrary = Get-ChildItem -LiteralPath $resolvedDirectory `
                -Filter '*beyond_the_stars_c.dll' -File -Recurse |
                Select-Object -First 1 -ExpandProperty FullName
            if ($NativeLibrary) { break }
        }
    }
}

if (-not $AbiLayoutTool) {
    $toolNames = @('beyond-the-stars.java-abi-layout.exe')
    $toolRoots = @(
        'build\Windows\native-dev\native\tests',
        'build\Windows\native-minimal\native\tests',
        'build\native-dev\native\tests',
        'build\native-minimal\native\tests'
    )
    foreach ($toolRoot in $toolRoots) {
        $resolvedRoot = Join-Path $repositoryRoot $toolRoot
        if (-not (Test-Path -LiteralPath $resolvedRoot -PathType Container)) { continue }
        foreach ($toolName in $toolNames) {
            $candidate = Get-ChildItem -LiteralPath $resolvedRoot -Filter $toolName -File -Recurse |
                Select-Object -First 1 -ExpandProperty FullName
            if ($candidate) {
                $AbiLayoutTool = $candidate
                break
            }
        }
        if ($AbiLayoutTool) { break }
    }
}

if ((-not $NativeLibrary -or -not $AbiLayoutTool) -and -not $SkipNativeBuild) {
    Push-Location $repositoryRoot
    try {
        & cmake --preset native-windows-dev
        if ($LASTEXITCODE -ne 0) { throw 'Native CMake configuration failed.' }
        & cmake --build --preset native-windows-dev `
            --target beyond_the_stars_c beyond-the-stars.java-abi-layout --parallel
        if ($LASTEXITCODE -ne 0) { throw 'Native shared-library build failed.' }
    } finally {
        Pop-Location
    }
    $NativeLibrary = Get-ChildItem -LiteralPath (Join-Path $repositoryRoot 'build\Windows\native-dev\native') `
        -Filter '*beyond_the_stars_c.dll' -File -Recurse |
        Select-Object -First 1 -ExpandProperty FullName
    $AbiLayoutTool = Get-ChildItem -LiteralPath (Join-Path $repositoryRoot 'build\Windows\native-dev\native\tests') `
        -Filter 'beyond-the-stars.java-abi-layout.exe' -File -Recurse |
        Select-Object -First 1 -ExpandProperty FullName
}

if (-not $NativeLibrary -or -not (Test-Path -LiteralPath $NativeLibrary -PathType Leaf)) {
    throw 'BeyondTheStars native library was not found. Pass -NativeLibrary or build BeyondTheStars::CAPI.'
}
$NativeLibrary = (Resolve-Path -LiteralPath $NativeLibrary).Path
if (-not $AbiLayoutTool -or -not (Test-Path -LiteralPath $AbiLayoutTool -PathType Leaf)) {
    throw 'Native ABI layout tool was not found. Pass -AbiLayoutTool or build its CMake target.'
}
$AbiLayoutTool = (Resolve-Path -LiteralPath $AbiLayoutTool).Path

$minimumJava = 25
$javaVersion = (& java -version 2>&1 | Select-Object -First 1) -replace '.*"([0-9]+).*', '$1'
if ([int]$javaVersion -lt $minimumJava) {
    throw "JDK $minimumJava or newer is required; detected Java $javaVersion."
}

foreach ($directory in @($mainOutput, $testOutput)) {
    if (Test-Path -LiteralPath $directory) {
        Remove-Item -LiteralPath $directory -Recurse -Force
    }
}
New-Item -ItemType Directory -Force -Path $mainOutput, $testOutput | Out-Null
$mainSources = @(Get-ChildItem -LiteralPath (Join-Path $bindingRoot 'src\main\java') -Filter '*.java' -File -Recurse | ForEach-Object FullName)
$testSources = @(Get-ChildItem -LiteralPath (Join-Path $bindingRoot 'src\test\java') -Filter '*.java' -File -Recurse | ForEach-Object FullName)

# Keep CreateProcess below Windows' command-line limit as the source inventory grows.
# javac parses quoted UTF-8 response-file entries; forward slashes avoid backslash escapes.
function Invoke-JavaCompilation([string[]]$CompilerArguments) {
    $responsePath = [IO.Path]::GetTempFileName()
    try {
        $quotedArguments = @($CompilerArguments | ForEach-Object { '"' + $_.Replace('\', '/') + '"' })
        [IO.File]::WriteAllLines($responsePath, $quotedArguments, [Text.UTF8Encoding]::new($false))
        & javac ("@" + $responsePath)
        if ($LASTEXITCODE -ne 0) { throw 'Java binding compilation failed.' }
    } finally {
        Remove-Item -LiteralPath $responsePath -Force
    }
}

Invoke-JavaCompilation (@('--release', '25', '-Xlint:all', '-Werror', '-d', $mainOutput) + $mainSources)
Invoke-JavaCompilation (@('--release', '25', '-Xlint:all', '-Werror', '-cp', $mainOutput, '-d', $testOutput) + $testSources)

$classPath = "$mainOutput$([IO.Path]::PathSeparator)$testOutput"
& java --enable-native-access=ALL-UNNAMED "-Dbeyondthestars.native.library=$NativeLibrary" `
    "-Dbeyondthestars.native.abi.layout.tool=$AbiLayoutTool" `
    -cp $classPath fr.vriege.beyondthestar.JavaBindingTestSuite
if ($LASTEXITCODE -ne 0) { throw 'Java binding test suite failed.' }
