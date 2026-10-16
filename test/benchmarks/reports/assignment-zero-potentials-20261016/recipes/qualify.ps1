$env:PATH='C:/Program Files/CMake/bin;C:/Program Files/JetBrains/CLion 2025.3/bin/mingw/bin;C:/PROGRA~1/JETBRA~1/CLION2~1.3/bin/ninja/win/x64;'+$env:PATH
$env:JAVA_HOME='C:/Users/riege/.jdks/openjdk-25.0.1'
$env:TEMP='C:/Users/riege/Documents/perso/MelonTrick/BeyondTheStars/build/cbs-adaptive-budget-20261012/temp'
$env:TMP=$env:TEMP
$env:PYTHONIOENCODING='utf-8'
python -X utf8 tools/test/development.py --scope zero-delta-qualification --policy build/ground-departure-profile-20261015/policy.json --build build/Windows/editor --configuration Release --jobs 2 --publication --output build/ground-departure-profile-20261015/qualification
exit $LASTEXITCODE
