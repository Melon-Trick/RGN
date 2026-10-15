$env:PATH='C:/Program Files/CMake/bin;C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin;C:/PROGRA~1/JETBRA~1/CLION2~1.3/bin/ninja/win/x64;'+$env:PATH
$env:JAVA_HOME='C:/Users/riege/.jdks/openjdk-25.0.1'
$env:TEMP='C:/Users/riege/Documents/perso/MelonTrick/BeyondTheStars/build/cbs-adaptive-budget-20261012/temp'
$env:TMP=$env:TEMP
$env:PYTHONIOENCODING='utf-8'
python -X utf8 tools/test/development.py --scope studio-timing-complete --policy build/ground-arrival-coverage-20261015/studio-policy.json --build build/Windows/editor --configuration Release --jobs 2 --output build/ground-arrival-coverage-20261015/studio-complete
exit $LASTEXITCODE
