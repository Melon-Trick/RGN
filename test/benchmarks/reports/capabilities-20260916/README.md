# Capacités effectives et contrats partagés — 16 septembre 2026

Commits : `43210c2a` (natif/C/Java), `7625acc5` (éditeur).
Le `.gitignore` possède son commit séparé `63670dd5`.

Ground, Surface et Volume partagent une déclaration de 25 groupes d'options et
des algorithmes natifs/adaptés. Engine, streaming et repères mobiles transmettent
le contrat réel ; ABI 1.36 et Java le rendent consultable. Les refus d'options
Ground/Surface et le calcul direction/courbure/vitesse sont consolidés.

Corrections fonctionnelles : coût fixe Ground appliqué, vitesse Surface calculée,
A* cinématique refusé sur les backends qui ne l'implémentent pas, budget Ground
appliqué aux expansions, traces de recherche remises à zéro avant le raccourci
dans un seul polygone. Les anciens algorithmes et seuils de validation restent.

## Résultats

Windows ARM64, LLVM-MinGW clang, Release. Aucun autre build ou audit lourd pendant
le comparatif temporel. La validation WSL globale reste non confirmée pour ce lot.

| Contrôle | Résultat |
| --- | --- |
| Suite complète finale | 137/137 |
| Profil minimal final | 77/77 |
| Java FFM complet et minimal | passent |
| Spotless et Javadoc | passent |
| Layouts ABI historiques/courants et parité Java | passent ; 140 entrées, 25 groupes |
| clang-tidy sur les unités modifiées | 22/22 sans diagnostic |
| Comparatif historique | 21/21, politique inchangée |
| jscpd | 688 fichiers, aucun clone au seuil du dépôt |
| Corps AST | 913 fichiers, 5 070 méthodes ; aucune nouvelle duplication substantielle de production exacte ou normalisée face à `9a6fe9f3` |
| PMD CPD | aucun groupe exact de production touchant les fichiers modifiés |

L'inventaire AST conserve 101 fichiers avec erreurs de parse, contre 100 au lot
précédent. Le nouveau cas est `native_api_query_capabilities.cpp` : macros d'ABI
non développées par Tree-sitter ; cette unité passe le compilateur et clang-tidy.
Les groupes courts et candidats anciens restent dans les rapports ; aucun zéro
sémantique global ni zéro code mort global n'est annoncé. CLion est indisponible.

Les contrats rejouent notamment les maillages externes Recast, régions, supports,
éditions, trajets inversés, publications, Surface pliée, corridors volumétriques,
24 cartes de l'éditeur, variantes de fluidité et variantes comfort ciblées.
Les preuves antérieures conservent leurs propres limites et refus.

## Comparatif inchangé

Référence conservée : `9a6fe9f329958b1e0140293393e1a3014a490be7`.
Huit paires alternées par benchmark et huit contrôles de référence, via les mêmes
modules/politique que le framework de régression. Les 21 contrats, métriques et
contrôles temporels passent. Exemples de médianes du programme de benchmark :

| Benchmark | Référence (ms) | Candidat (ms) |
| --- | --- | --- |
| Ground navigation | 183,393 | 181,617 |
| Surface navigation | 38,349 | 37,979 |
| Trajectory | 682,599 | 692,814 |

Ces valeurs valident l'absence de régression détectée dans cette campagne ; aucun
gain général de performance n'est revendiqué. Le plafond est celui du framework,
pas une promesse de durée constante pour tout terrain.

La campagne a tourné avant les commits, avec HEAD `63670dd5` et les modifications
déjà compilées. `provenance.json`, le patch des commits et les SHA-256 des sources
et binaires permettent d'identifier le candidat réel.

## Régressions et refus conservés

- Le nouveau test C exécuté avec l'ancienne DLL accepte à tort A* cinématique
  Ground : échec reproduit, puis contrat vert avec la nouvelle DLL.
- Les trois échelles de la fixture Ground reproduisent le dépassement d'expansions
  et les traces périmées avant correction ; elles passent après.
- Les coûts Ground de requête/estimation concordent ; les coûts fixes produisent
  une différence mesurée. La Surface pliée applique les bornes de vitesse et
  d'accélération latérale. Les options polygonales actives non supportées sont
  refusées en requête et estimation.
- Les premières suites complètes/minimales refusent les deux exports absents de
  la liste ABI. La liste est complétée par ces deux ajouts, sans retirer d'export.
- Le contrôle des défauts numériques refuse initialement la nouvelle macro
  `BTS_QUERY_CAPABILITIES_INIT`. Son initialisation ABI est classée explicitement
  dans la baseline (93 entrées) ; aucun seuil comportemental n'est assoupli.
- CMake refuse le premier placement des profils qui créait Ground → providers.
  Chaque profil appartient maintenant à son backend ; le graphe des dépendances
  n'a pas été élargi pour contourner ce refus.

## Preuves et rejeu

[Archive des rapports, logs, source/ABI, contrôles et manifestes SHA-256](evidence.zip).
Elle contient les tentatives négatives, les résultats finaux, les sorties brutes
des 21 benchmarks, les audits, les rapports compacts de la dernière campagne
éditeur et les données natives ayant produit les images. Les rapports compacts
omettent seulement le champ volumineux `inspections` ; leurs traces d'agents,
réglages et verdicts restent inchangés, avec SHA-256 du rapport original.
Deux rapports Ground/Flight sont également conservés intacts. Les images ci-dessous ont été
inspectées ; elles proviennent des tests natifs, pas d'une capture du GUI.

![Maillage, obstacles et corridors](obstacle-3d.png)
![Progression de la boucle](motion-loop.png)

```powershell
ctest --test-dir build/Windows/native-dev --output-on-failure
ctest --test-dir build/Windows/native-minimal --output-on-failure
.\bindings\java\run_tests.ps1 -SkipNativeBuild
python test/benchmarks/reports/jump-range-20260916/compare.py `
  build/Windows/unification-reference-9a6fe9f3 build/Windows/native-dev `
  "$env:TEMP/bts-capabilities-replay"
```

La [matrice des options](../../../../docs/query_capabilities.md) et la
[revue transversale](../../../../docs/extensibility_audit.md) sont mises à jour.
ARCH-001 reste ouvert pour les politiques personnalisées hors de Volume/Int3,
les ports hôtes providers/planners/modèles/loaders et le lissage remplaçable.
La parité des fonctions C existantes n'est pas celle de toutes les interfaces C++.
PUB-001, SEM-001 et SURF-001 conservent leurs critères propres.
