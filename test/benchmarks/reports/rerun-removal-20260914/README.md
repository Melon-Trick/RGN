# EDIT-001 — retrait Rerun et lanceurs de l'éditeur

14 septembre 2026. Navigation Studio existait déjà : aucune réécriture de son
interface, de sa navigation, de ses rapports ou de sa chronologie dans ce lot.

## Changements

- Retrait de `tools/rerun` : SDK, viewer local ignoré, installateurs, adaptateur,
  cible CMake et dépendance Arrow. L'ancien `run_visual_tests.ps1` est supprimé.
- Le laboratoire écrit directement JSON/NDJSON. Les champs historiques des
  frames/événements restent présents ; les dimensions corporelles sont ajoutées.
  `geometry.ndjson` conserve terrain, routes, trajectoires et enveloppes qui
  étaient auparavant envoyés au viewer. Les douze scénarios et seuils restent identiques.
- L'inclusion du laboratoire vers l'ancien `navigation/runtime` est corrigée
  vers le propriétaire actuel `engine/world` pour permettre sa compilation.
- `tools/editor/run.ps1` et `run.sh` construisent puis lancent la cible existante,
  acceptent une scène et les arguments natifs, avec option de lancement sans build.
- CMake, CI qualité, format/lint, exclusions, notices et documentation sont nettoyés.
  `test/integrations/foxglove` et les preuves historiques restent intacts.

## Validation retenue

- WSL Ubuntu x86-64, GCC Release : éditeur et laboratoire construits ensemble.
  [16/16 CTest](tests.log), [JUnit](tests.xml) : quatre suites éditeur et douze
  scénarios physiques, aucun échec ni test ignoré.
- [Vérification des douze exports](telemetry-check.json) : frames chronologiques,
  champs historiques, événements de début/fin, géométrie et absence de nouvelles
  sorties RRD/MCAP. [Vérificateur](verify_telemetry.py) rejouable après CTest.
- [Analyse Clang-tidy ciblée](lint.log) de télémétrie/main sans diagnostic propre
  au code modifié ; [10 tests des outils](tool-tests.log) passent.
- Lanceur Windows exécuté avec `-SkipBuild`, scène positionnelle et arguments de
  capture ; attente de sortie et transmission des arguments vérifiées. Une instance
  utilisateur déjà ouverte verrouillait la réédition du binaire Windows : le lot
  ne revendique pas une recompilation Windows complète via le script.
- [Lanceur Linux avec build incrémental](launch-linux.log), capture native sous
  Xvfb, puis fermeture automatique. Les captures Windows/Linux ont été inspectées.
  [Windows](editor-launch-windows.png), [Linux](editor-launch-linux.png) : terrain
  plat gris, grille, palette d'objets, onglets et chronologie de l'éditeur existant.
- Audit de duplication : 999 sources, 5 167 corps Tree-sitter, 96/96 unités de
  couverture compilateur et douze passes CPD 7.27.0 à 100 tokens. Le build ciblé
  omet les tests natifs ; `native/tests/include` a été ajouté au contrôle isolé
  d'`engine_region_publication_tests.cpp`, puis celui-ci a passé le compilateur.
  Le registre est actualisé après lecture des candidats : retraits Rerun et
  accesseurs, mappings JSON, labels et commandes UI des lots éditeur récents.
  Les seuils et le contrôleur d'approbations restent inchangés.
  [Contrôle des 972 décisions](duplication-review.json),
  [candidats retirés/actualisés](review-diff.json).

## Rejouer

```sh
cmake -S . -B build/rerun-removal -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBEYONDTHESTARS_BUILD_LAB=ON -DBEYONDTHESTARS_BUILD_EDITOR=ON \
  -DBEYONDTHESTARS_NATIVE_ENABLE_GROUND=ON -DBEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE=ON \
  -DBEYONDTHESTARS_NATIVE_BUILD_TESTS=OFF -DBEYONDTHESTARS_NATIVE_INSTALL=OFF
cmake --build build/rerun-removal --parallel 4 --target beyond-the-stars.lab \
  beyond-the-stars.editor beyond-the-stars.editor-tests \
  beyond-the-stars.editor-input-tests beyond-the-stars.editor-report-tests
ctest --test-dir build/rerun-removal -R 'editor-|lab-' --output-on-failure
python3 test/benchmarks/reports/rerun-removal-20260914/verify_telemetry.py
BTS_EDITOR_BUILD_DIR=build/rerun-removal xvfb-run -a bash tools/editor/run.sh \
  --capture /tmp/editor.ppm
```

Les capacités physiques futures de l'éditeur et l'import de télémétries du
laboratoire restent suivis par EDIT-001. Ce retrait ne change aucun algorithme
natif ; aucune campagne de performance ou validation macOS n'est revendiquée.
