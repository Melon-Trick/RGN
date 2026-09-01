[CmdletBinding()]
param(
    [string]$NativeLibrary,
    [switch]$SkipNativeBuild
)

$ErrorActionPreference = 'Stop'
$platformRoot = $PSScriptRoot
$repositoryRoot = (Resolve-Path -LiteralPath (Join-Path $platformRoot '..\..')).Path

if (-not $NativeLibrary -and $SkipNativeBuild) {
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

if ($SkipNativeBuild -and (-not $NativeLibrary -or -not (Test-Path -LiteralPath $NativeLibrary -PathType Leaf))) {
    throw 'BeyondTheStars native library was not found. Pass -NativeLibrary or allow its build.'
}

if ($NativeLibrary) {
    $NativeLibrary = (Resolve-Path -LiteralPath $NativeLibrary).Path
}

# Keep native discovery independent from Gradle configuration-cache reuse. The
# Fabric process inherits this value even when runClient was already configured
# by a previous Gradle invocation.
if ($NativeLibrary) {
    $env:BEYOND_THE_STARS_MINECRAFT_NATIVE_LIBRARY = $NativeLibrary
}

$javaVersion = (& java -version 2>&1 | Select-Object -First 1) -replace '.*"([0-9]+).*', '$1'
if ([int]$javaVersion -lt 22) {
    throw "JDK 22 or newer is required; detected Java $javaVersion."
}

$gradleArguments = @('-p', $platformRoot, ':fabric-1.21.11:runClient')
if ($NativeLibrary) {
    $gradleArguments += "-PnativeLibrary=$NativeLibrary"
}
& (Join-Path $platformRoot 'gradlew.bat') @gradleArguments
if ($LASTEXITCODE -ne 0) { throw 'Minecraft development client failed.' }
