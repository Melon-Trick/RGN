[CmdletBinding()]
param(
    [string]$NativeLibrary,
    [switch]$SkipNativeBuild
)

$ErrorActionPreference = 'Stop'
$platformRoot = $PSScriptRoot
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $platformRoot '..\..')).Path
$mingwRuntime = 'C:\Program Files\JetBrains\CLion 2025.3\bin\mingw\bin'
if (Test-Path -LiteralPath $mingwRuntime -PathType Container) {
    $env:Path = "$mingwRuntime$([IO.Path]::PathSeparator)$env:Path"
}

if (-not $NativeLibrary) {
    $searchRoots = @(
        'build\Windows\native-dev\native',
        'build\Windows\ide-dev\native',
        'build\native-dev\native',
        'build\native-minimal\native'
    )
    foreach ($relativeRoot in $searchRoots) {
        $root = Join-Path $repositoryRoot $relativeRoot
        if (-not (Test-Path -LiteralPath $root -PathType Container)) { continue }
        $NativeLibrary = Get-ChildItem -LiteralPath $root -Filter '*beyond_the_stars_c.dll' `
            -File -Recurse | Select-Object -First 1 -ExpandProperty FullName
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
    $nativeRoot = Join-Path $repositoryRoot 'build\Windows\native-dev\native'
    $NativeLibrary = Get-ChildItem -LiteralPath $nativeRoot -Filter '*beyond_the_stars_c.dll' `
        -File -Recurse | Select-Object -First 1 -ExpandProperty FullName
}

if (-not $NativeLibrary -or -not (Test-Path -LiteralPath $NativeLibrary -PathType Leaf)) {
    throw 'BeyondTheStars native library was not found. Pass -NativeLibrary or allow its build.'
}
$NativeLibrary = (Resolve-Path -LiteralPath $NativeLibrary).Path

# Keep native discovery independent from Gradle configuration-cache reuse. The
# Fabric process inherits this value even when runClient was already configured
# by a previous Gradle invocation.
$env:BEYOND_THE_STARS_MINECRAFT_NATIVE_LIBRARY = $NativeLibrary

$javaVersion = (& java -version 2>&1 | Select-Object -First 1) -replace '.*"([0-9]+).*', '$1'
if ([int]$javaVersion -lt 22) {
    throw "JDK 22 or newer is required; detected Java $javaVersion."
}

& (Join-Path $platformRoot 'gradlew.bat') -p $platformRoot `
    ':fabric-1.21.11:runClient' "-PnativeLibrary=$NativeLibrary"
if ($LASTEXITCODE -ne 0) { throw 'Minecraft development client failed.' }
