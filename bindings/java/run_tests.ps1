[CmdletBinding()]
param(
    [string]$NativeLibrary,
    [switch]$SkipNativeBuild
)

$ErrorActionPreference = 'Stop'
$bindingRoot = $PSScriptRoot
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $bindingRoot '..\..')).Path
$outputRoot = Join-Path $bindingRoot 'build\manual'
$mainOutput = Join-Path $outputRoot 'main'
$testOutput = Join-Path $outputRoot 'test'

if (-not $NativeLibrary) {
    $names = @('beyond_the_stars_c.dll', 'libbeyond_the_stars_c.dll')
    $directories = @(
        'build\Windows\native-dev\native',
        'build\Windows\ide-dev\native',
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
}

if (-not $NativeLibrary -and -not $SkipNativeBuild) {
    Push-Location $repositoryRoot
    try {
        & cmake --preset native-windows-dev
        if ($LASTEXITCODE -ne 0) { throw 'Native CMake configuration failed.' }
        & cmake --build --preset native-windows-dev --target beyond_the_stars_c --parallel
        if ($LASTEXITCODE -ne 0) { throw 'Native shared-library build failed.' }
    } finally {
        Pop-Location
    }
    $NativeLibrary = Get-ChildItem -LiteralPath (Join-Path $repositoryRoot 'build\Windows\native-dev\native') `
        -Filter '*beyond_the_stars_c.dll' -File | Select-Object -First 1 -ExpandProperty FullName
}

if (-not $NativeLibrary -or -not (Test-Path -LiteralPath $NativeLibrary -PathType Leaf)) {
    throw 'BeyondTheStars native library was not found. Pass -NativeLibrary or build BeyondTheStars::CAPI.'
}
$NativeLibrary = (Resolve-Path -LiteralPath $NativeLibrary).Path

$minimumJava = 22
$javaVersion = (& java -version 2>&1 | Select-Object -First 1) -replace '.*"([0-9]+).*', '$1'
if ([int]$javaVersion -lt $minimumJava) {
    throw "JDK $minimumJava or newer is required; detected Java $javaVersion."
}

$mingwRuntime = 'C:\Program Files\JetBrains\CLion 2025.3\bin\mingw\bin'
if (Test-Path -LiteralPath $mingwRuntime -PathType Container) {
    $env:Path = "$mingwRuntime$([IO.Path]::PathSeparator)$env:Path"
}

if (Test-Path -LiteralPath $outputRoot) {
    Remove-Item -LiteralPath $outputRoot -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $mainOutput, $testOutput | Out-Null
$mainSources = @(Get-ChildItem -LiteralPath (Join-Path $bindingRoot 'src\main\java') -Filter '*.java' -File -Recurse | ForEach-Object FullName)
$testSources = @(Get-ChildItem -LiteralPath (Join-Path $bindingRoot 'src\test\java') -Filter '*.java' -File -Recurse | ForEach-Object FullName)

& javac --release 22 -Xlint:all -Werror -d $mainOutput $mainSources
if ($LASTEXITCODE -ne 0) { throw 'Java binding compilation failed.' }
& javac --release 22 -Xlint:all -Werror -cp $mainOutput -d $testOutput $testSources
if ($LASTEXITCODE -ne 0) { throw 'Java binding test compilation failed.' }

$classPath = "$mainOutput$([IO.Path]::PathSeparator)$testOutput"
& java --enable-native-access=ALL-UNNAMED "-Dbeyondthestars.native.library=$NativeLibrary" `
    -cp $classPath fr.vriege.beyondthestar.JavaBindingSmokeTest
if ($LASTEXITCODE -ne 0) { throw 'Java binding smoke test failed.' }
