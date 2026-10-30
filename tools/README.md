# Outils du dépôt

Tri du 11 septembre 2026 : 51 scripts d'entrée ou de support examinés, avec les
appels CMake/CI, imports, recettes et découvertes de tests. Les références statiques
indiquent des usages possibles, pas une mesure de fréquence d'exécution.

| Répertoire | Usage conservé | Point d'entrée |
| --- | --- | --- |
| `../modules/rgn-studio` | Produit Studio : terrain et navigation natifs, deux vues, imports, runner multi-acteurs | [Utilisation](../modules/rgn-studio/README.md), [audit des remplacements](../modules/rgn-studio/TOOL_AUDIT.md) |
| `scene` | Lecteur OBJ commun à l’éditeur et aux contrats Recast | `obj_mesh.h` |
| `config` | Génération et contrôle du schéma de configuration ; tests CMake | `generate_navigation_config.py`, `audit_numeric_defaults.py` |
| `docs` | Contrôle des commentaires d'en-têtes publics | `check_public_header_docs.cmake` |
| `format` | Formatage C++ et Java, Windows et Linux | `run_clang_format.*`, `run_java_format.ps1` |
| `lint` | Analyse statique, duplication et couverture du parseur | [Recettes et contrôles](lint/DUPLICATION.md) |
| `test` | Framework de non-régression, benchmarks, calibration et tests Windows | [Framework](test/NATIVE_REGRESSION.md) |
| `visualization` | Images issues des captures natives ; génération automatisée via CTest | `run_obstacle_evidence.py`, renderers Ground, motion, streaming et [mesures des catalogues](test/NATIVE_REGRESSION.md#reference-controls-and-machine-calibration) |
| `profiling` | Flamegraphs ; autres analyseurs disponibles à la demande | [Installation sélective](profiling/README.md) |
| `codebase-memory-mcp` | Fork local optionnel pour explorer le code ; limites suivies par TOOL-001 | [Installation et limites](codebase-memory-mcp/README.md) |
| `../modules/rgn-engine/tools` | Simulateur de soak, cible CMake et workflow `native-soak.yml` | `rgn.simulator` |

Les deux tests de lint sans référence nominale sont exécutés par découverte
(`test_*.py`). Le wrapper PowerShell jscpd offre le même audit que son équivalent
Bash sous Windows. Ils sont conservés. Les renderers de rapports historiques
restent nécessaires pour reproduire les preuves retenues.

`visualization/render_motion_anticipation.py` compare deux captures CSV natives
du contrôleur sur le terrain source, avec la même échelle dans les quatre vues.
Passer les fichiers avant/après, la destination PNG et le pas fixe `--step`.

`visualization/render_group_navigation.py` affiche les mouvements physiques des
groupes issus de CTest `group-navigation` : CSV, journal natif complet, PNG.

Rerun, son SDK, ses installateurs et son ancien lanceur sont retirés. Le laboratoire
conserve ses contrats JSON/NDJSON et ses scénarios CTest. L'outil visuel existant se
lance avec `../modules/rgn-studio/run.ps1` ou `../modules/rgn-studio/run.sh` ; voir [Navigation Studio](../modules/rgn-studio/README.md).

Le bootstrap de profilage télécharge désormais seulement FlameGraph par défaut.
Les sept autres sources épinglées sont optionnelles (`--tool` / `--all`) et ne sont
plus récupérées systématiquement. Aucun cache existant ni fork local n'a été supprimé.

Avant un prochain retrait, vérifier les appels directs, imports, tests découverts,
recettes manuelles et consommateurs externes documentés, puis retirer les références
obsolètes avec le script. Une absence de résultat dans `rg` ne suffit pas à conclure.

Pour éviter les historiques Git répétés dans IntelliJ/CLion, lancer
`python tools/lint/check_ide_vcs.py`. `--fix` garde seulement le dépôt principal,
ignore les racines des références/clones dans l'IDE et sauvegarde les anciens
réglages sous `build/ide-vcs-backups`. Aucun worktree ni commit n'est supprimé.
Les réglages restent locaux ; si l'IDE garde l'ancien affichage, recharger le projet.
