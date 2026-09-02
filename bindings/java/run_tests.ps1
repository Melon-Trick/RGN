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

if (Test-Path -LiteralPath $outputRoot) {
    Remove-Item -LiteralPath $outputRoot -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $mainOutput, $testOutput | Out-Null
$mainSources = @(Get-ChildItem -LiteralPath (Join-Path $bindingRoot 'src\main\java') -Filter '*.java' -File -Recurse | ForEach-Object FullName)
$testSources = @(Get-ChildItem -LiteralPath (Join-Path $bindingRoot 'src\test\java') -Filter '*.java' -File -Recurse | ForEach-Object FullName)

& javac --release 25 -Xlint:all -Werror -d $mainOutput $mainSources
if ($LASTEXITCODE -ne 0) { throw 'Java binding compilation failed.' }
& javac --release 25 -Xlint:all -Werror -cp $mainOutput -d $testOutput $testSources
if ($LASTEXITCODE -ne 0) { throw 'Java binding test compilation failed.' }

$classPath = "$mainOutput$([IO.Path]::PathSeparator)$testOutput"
& java --enable-native-access=ALL-UNNAMED "-Dbeyondthestars.native.library=$NativeLibrary" `
    "-Dbeyondthestars.native.abi.layout.tool=$AbiLayoutTool" `
    -cp $classPath fr.vriege.beyondthestar.JavaBindingTestSuite
if ($LASTEXITCODE -ne 0) { throw 'Java binding test suite failed.' }
