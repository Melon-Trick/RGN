# Engine et validation Windows ARM64 — 10 septembre 2026

Le build Engine est désormais utilisable avec la chaîne LLVM MinGW/libc++ déjà
présente sur la machine. WSL reste bloqué ; cette campagne Windows valide le
produit natif et ses consommateurs sans attendre son redémarrage.

## Défauts reproduits et corrections

Avant correction, `navigation_engine_requests.cpp` échoue à compiler :
`std::atomic<std::shared_ptr<AsyncRequestState>>` demande une spécialisation C++20
absente de cette libc++. Engine utilise maintenant `AtomicSharedPtr`, le wrapper
existant des publications World et multi-domaines. Ses lectures acquire et
publications release remplacent les mêmes opérations explicites, en conservant
l'ownership et la durée de vie de la requête. Les contrôles d'annulation et de
génération restent actifs.

Deux conversions implicites empêchaient ensuite la compilation stricte des tests :
la promotion en double d'une distance dans `path-following` et le stockage sur
un octet du type de polygone Ground. Elles sont désormais explicites, avec les
mêmes valeurs et sans désactiver `-Werror` ni les avertissements de conversion.

La première suite donnait 79/80 succès. Le diagnostic du test existant
`engine-scheduler-memory` situe son échec dans `destinationOwnership` : le budget
de fixture de 4 096 octets refuse une petite deque libc++ qui demande **4 100
octets**, bloc et map compris. Le budget de cette fixture passe à 8 192 octets.
Le gros lot de 1 024 destinations représente déjà 12 288 octets de payload et
reste refusé. Les assertions de rollback, échange sans allocation, propriété
du ledger et retour exact des charges sont conservées. Aucun budget de production
ne change. Deux includes inutilisés sont aussi retirés.

## Résultats

- Build complet Release réussi : bibliothèque native, DLL C, outils, tests et
  benchmarks ; Clang 23.1.0, LLVM MinGW `20260826`, libc++, Windows ARM64.
- **80/80 tests fonctionnels** passent en 9,58 s, dont les trois corpus Recast
  externes, publications asynchrones Engine, budgets, snapshots, Ground/Motion,
  contrats C et quatre rendus automatiques.
- **21/21 contrats de benchmark** passent en 9,72 s, exécutés ensuite en série.
  Toutes les baselines sont inchangées. `ground-streaming` mesure 229,754 ms pour
  32 recherches, soit 7,1798 ms par requête, sur 250 000 triangles et 128 tuiles.
  Il conserve 1 140 points, le checksum 38 496, zéro rebuild à chaud et une seule
  tuile reconstruite après édition.
- **31/31 intégrations Minecraft** chargent la DLL Windows actuelle : 17 navigation
  et 14 replay, sans échec ni test ignoré. L'architecture Gradle est vérifiée avec
  Microsoft OpenJDK 25.0.3 ARM64.
- Le test mémoire final passe encore après nettoyage de son include. Son balayage
  injecte cinq pannes d'allocation de soumission ; aucune assertion n'est retirée.
- Format des 504 fichiers et scan des 790 sources de production réussis.

Les mesures Windows ne constituent ni une comparaison avant/après ni une
comparaison de systèmes : le code Engine antérieur ne compilait pas sur cette
chaîne. **PERF-001 sous WSL reste ouvert**, comme la série alternée de huit paires.
La branche GCC utilisant la spécialisation atomique native reste à rejouer sous
WSL. Les tests Minecraft utilisent des observations simulées et ne remplacent
pas une session physique interactive en jeu.

Clang-tidy 23 reste rouge sur **huit diagnostics dans des headers inchangés** :
constructeurs implicites des allocateurs, `MultiDomainGraph`,
`NavigationModifierQueryFilter` et `VolumeBuildRegion`, et promotions bitwise de
`navigation_types.h` / `volume_region_matrix.h`. Les deux includes locaux signalés
ont été corrigés ; aucune règle n'est désactivée. Il faut distinguer les conversions
intentionnelles d'allocateurs des conversions accidentelles avant d'ajouter `explicit`.

Suite du même jour : ces huit alertes sont corrigées dans le
[lot Clang-tidy 23](../clang-tidy-23/README.md), qui conserve aussi l'inventaire
des autres diagnostics du balayage global. Les résultats ci-dessus restent ceux
de la campagne WIN-001.

Les résultats, compteurs et SHA-256 sont dans [validation.json](validation.json).
Journaux et probes : `build/engine-windows-*`. DLL validée :
`build/Windows/native-dev/native/libbeyond_the_stars_c.dll`.

## Preuve visuelle

Les quatre images sont produites par CTest sous
`build/Windows/native-dev/visual-evidence/Release`. Les planches 3D et boucle ont
été relues. La planche 3D est archivée ici avec les métriques du calcul Windows.

![Maillage, obstacles et corridors natifs sous Windows ARM64](obstacle-3d.png)

## Reproduction PowerShell

Le dossier `build/Windows/native-dev` de cette campagne est configuré en **Release**.
La chaîne locale est `build/toolchains/llvm-mingw-20260826-ucrt-aarch64` ; CMake et
Ninja proviennent de CLion 2026.1 installé dans `%LOCALAPPDATA%/Programs`.

```powershell
$clion = Join-Path $env:LOCALAPPDATA 'Programs/CLion 2026.1'
$cmake = Join-Path $clion 'bin/cmake/win/aarch64/bin/cmake.exe'
$ctest = Join-Path $clion 'bin/cmake/win/aarch64/bin/ctest.exe'
$ninja = Join-Path $clion 'bin/ninja/win/aarch64/ninja.exe'
$compiler = (Resolve-Path build/toolchains/llvm-mingw-20260826-ucrt-aarch64/bin).Path
python -m venv build/Windows/visual-venv
& build/Windows/visual-venv/Scripts/python.exe -m pip install -r tools/visualization/requirements.txt
$visualPython = (Resolve-Path build/Windows/visual-venv/Scripts/python.exe).Path
& $cmake -S . -B build/Windows/native-dev -G Ninja `
  "-DCMAKE_MAKE_PROGRAM=$ninja" `
  "-DCMAKE_C_COMPILER=$compiler/aarch64-w64-mingw32-clang.exe" `
  "-DCMAKE_CXX_COMPILER=$compiler/aarch64-w64-mingw32-clang++.exe" `
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON `
  -DBEYONDTHESTARS_NATIVE_ENABLE_GROUND=ON -DBEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE=ON `
  -DBEYONDTHESTARS_NATIVE_BUILD_TESTS=ON -DBEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS=ON `
  -DBEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS=ON -DBEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE=ON `
  "-DPython3_EXECUTABLE=$visualPython"
& $cmake --build build/Windows/native-dev --parallel 4
$env:CMAKE_GENERATOR = 'Ninja'
$env:Path = "$(Split-Path $ninja);$compiler;$env:Path"
& $ctest --test-dir build/Windows/native-dev -E benchmark-contract --output-on-failure --parallel 4
& $ctest --test-dir build/Windows/native-dev -R benchmark-contract --output-on-failure --parallel 1
```

Pour Minecraft : tâches `:common:replay:nativeIntegrationTest`,
`:common:navigation:nativeIntegrationTest` et `verifyArchitecture`, avec
`-PnativeLibrary` pointant vers la DLL ci-dessus, Java 25 ARM64, `--no-daemon`
et `GRADLE_USER_HOME` pointant vers `build/gradle-cache-windows`, distinct du cache Linux.
