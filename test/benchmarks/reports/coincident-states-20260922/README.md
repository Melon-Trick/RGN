# États de recherche coïncidents — 22 septembre 2026

Implémentation `67a8a96658002bf1e1a8df5b56e3c5561d0f4b39` sur `main`, référence `441c3faa4078ad1d3e95e114dcd9fd730608aebd`.
Windows ARM64, Release LLVM-MinGW, profil `native-common.json`, seuils inchangés.
Les campagnes enregistrent le HEAD antérieur et les binaires ; le manifeste
associe le commit final aux deux sources testées.

32 liens arrivant chez le même provider, exactement au même point, consommaient
32 états distincts. Le test échoue avant correction avec trois expansions
autorisées ; il arrive après correction en trois expansions. Le second cas
vérifie qu'un lien moins coûteux conserve son identifiant et son payload.
Les positions seulement proches restent distinctes. Un tableau de sondage
admis avant allocation remplace la table de hachage à allocation par entrée.

## Validation

- Référence : 144/144 tests fonctionnels ; candidat : 163/163, dont les corpus
  Recast originaux/édités dans les deux sens. 21 contrats et 21 comparatifs passent.
- Contrat multi-domain dans le profil minimal ; suites Java complète/minimale.
- Clang-tidy des deux unités : aucun diagnostic dans le code propriétaire.
- Audit AST : aucun groupe exact/normalisé substantiel ni erreur de parsing
  dans les deux fichiers modifiés ; ce n'est pas une preuve de zéro duplication globale.
- Rejeu visuel natif existant, ci-dessous ; il ne représente pas les routes pondérées refusées.

L'index intermédiaire allouant par état passe aussi la campagne, mais le temps
interne de recherche multi-domain augmente de 15,695 à 17,359 ms. Cette version
et ses mesures restent archivées. Avec l'index compact, les médianes internes
sont 17.277 / 18.214 ms
(contrôle 17.431 ms).
Le premier essai interrompu par un verrou de rapport est conservé dans le
[lot du framework](../report-publication-20260922/README.md).

## Comparatifs

Durées de processus en ms, huit triplets après chauffe. Les coûts internes,
compteurs et échantillons individuels restent dans `evidence.zip`.

| Benchmark | Référence | Candidat | Contrôle |
| --- | ---: | ---: | ---: |
| clearance | 40.558 | 39.452 | 40.894 |
| registry-pipeline | 1557.412 | 1552.059 | 1555.185 |
| navigation-pipeline | 486.795 | 484.389 | 485.348 |
| kinematic-pathfinding | 2016.323 | 2015.780 | 2015.141 |
| runtime-scalability | 2520.077 | 2598.205 | 2477.249 |
| world-state | 69.058 | 68.527 | 68.448 |
| snapshot-cow | 120.620 | 117.336 | 118.301 |
| production-runtime | 139.285 | 140.827 | 140.184 |
| volume-query | 62.349 | 63.029 | 63.574 |
| surface-navigation | 51.163 | 50.517 | 50.939 |
| navigation-engine | 72.069 | 72.494 | 70.613 |
| ground-navigation | 245.848 | 240.412 | 242.207 |
| ground-streaming | 435.831 | 444.799 | 444.420 |
| ground-scenarios | 38.899 | 38.918 | 38.513 |
| avoidance | 92.291 | 94.049 | 93.048 |
| multi-domain | 38.508 | 38.611 | 38.119 |
| trajectory | 925.176 | 916.353 | 924.520 |
| trajectory-retarget | 256.773 | 260.250 | 256.319 |
| path-following | 133.541 | 132.761 | 133.413 |
| advanced-runtime | 62.558 | 62.533 | 62.807 |
| link-publication | 21.771 | 22.234 | 21.704 |

## Limites

Les **16 refus high-level sous congestion du corpus Recast persistent** :
80/96 arrivées, mêmes refus avec la politique hôte équivalente. Ce correctif
ne clôt pas PLAN-001, les oscillations de routes, ni les consommateurs Engine/Studio.
Le profil commun Windows ne remplace pas les contrôles Linux de streaming/catalogues.
WSL reste indisponible pour ce lot ; REG-002 conserve sa dette d'horloge.

Rejeu : `python tools/test/run_native_regression.py --policy tools/test/regression/profiles/native-common.json --reference-build build/Windows/congestion-reference --candidate-build build/Windows/native-dev --output build/congestion-search/replay --cmake build/toolchains/editor-build-tools/cmake/data/bin/cmake.exe --ctest build/toolchains/editor-build-tools/cmake/data/bin/ctest.exe`.

![Rejeu natif du terrain et des trajets](obstacle-3d.png)
