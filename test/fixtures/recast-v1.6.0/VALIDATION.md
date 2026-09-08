# Ground detail portals — validation du 8 septembre 2026

Rapport historique du commit `f67d25e9`. Le correctif suivant et les résultats
actualisés sont dans [ORIGIN_VALIDATION.md](ORIGIN_VALIDATION.md).

Le correctif conserve les trajets que l'ancien générateur perdait sur le donjon
Recast. L'audit complet reste **partiellement en échec** : la parité générale
streaming/monolithique n'est pas démontrée.

## Environnement et protocole

Ubuntu 24.04 sous WSL2, Linux 6.6.87.2, ARM64, GCC 13.3, CMake 3.28.3,
bibliothèque native **Debug**, Ground et avoidance activés, JDK 25. Les mesures
ne valident pas une DLL Engine Windows ni une exécution Minecraft en jeu.

Les trois scènes proviennent de [Recast Navigation v1.6.0](https://github.com/recastnavigation/recastnavigation/tree/v1.6.0/RecastDemo/Bin/Meshes).
Les fichiers sont intacts, avec licence et SHA-256 dans `manifest.json`.
Le [README](README.md) donne les commandes reproductibles et le contrat exact.

Profil commun : cellules 0,3 × 0,2 m, rayon 0,6 m, hauteur 2 m, montée 0,9 m,
saut 1,25 m / 4 m, chute 3 m ; génération de links désactivée ou plafonnée à
8 192. Streaming : tuiles 16 m, bordure 2 m, coarse ×2, raffinement asynchrone
attendu avant requête. Recherche sans résultat partiel.

64 paires tirées avec `mt19937`, seed 42, parmi les centres des polygones du
monolithique initial ; chaque paire est parcourue dans les deux sens. La phase 1
retire les triangles dont le centroïde est à moins de 3 m en X et Y d'un centre
fixé, puis reprend les mêmes points. Le retrait traverse toutes les hauteurs de
cette colonne ; ce n'est pas une simulation des entrées physiques d'un joueur.

## Régression avant/après sur le même donjon

Le générateur de portails de `34fc2d35` est lié à la place du nouveau générateur,
avec le même test de corpus, la même bibliothèque restante, le même seed et les
mêmes paramètres. La régression échoue avant et passe après correction.

| Phase, sans links | Requêtes | Succès monolithiques | Trajets perdus avant | Trajets perdus après |
|---|---:|---:|---:|---:|
| Initiale | 128 | 98 | 54 | 0 |
| Après édition | 128 | 48 | 14 | 0 |

Les portails utilisent désormais les triangles détaillés capturés par l'extracteur
de corridor existant. Un probe sur la publication fine d'`undulating` observait
310 rejets de hauteur sur 395 candidats avec les anciens sommets simplifiés.
Les tolérances de projection et de montée restent inchangées. La coalescence
des intervalles colinéaires d'une même cellule préserve les ouvertures planes.

## Audit externe complet

Chaque ligne représente 128 comparaisons. « Perdus » signifie succès monolithique
et échec streaming ; « Extras » l'inverse. « Actions » compte les trajets où le
**nombre** d'actions diffère lorsque les deux recherches réussissent. Le ratio est
le maximum longueur streaming / longueur monolithique, pour une référence > 1 m,
avec plancher à 1. Ces colonnes ne prouvent pas l'identité des actions ou la
validité corporelle des trajets.

| Scène | Mode | Phase | Succès mono | Perdus | Extras | Actions | Ratio max |
|---|---|---:|---:|---:|---:|---:|---:|
| dungeon | walk | 0 | 98 | 0 | 4 | 0 | 1.02845 |
| dungeon | walk | 1 | 48 | 0 | 2 | 0 | 1.04549 |
| dungeon | links | 0 | 98 | 0 | 4 | 2 | 1.02845 |
| dungeon | links | 1 | 48 | 0 | 2 | 0 | 1.04549 |
| nav_test | walk | 0 | 46 | 0 | 8 | 0 | 1.04143 |
| nav_test | walk | 1 | 46 | 0 | 8 | 0 | 1.12433 |
| nav_test | links | 0 | 47 | 0 | 8 | 11 | 1.04143 |
| nav_test | links | 1 | 47 | 0 | 8 | 11 | 1.12433 |
| undulating | walk | 0 | 128 | 1 | 0 | 0 | 1.05334 |
| undulating | walk | 1 | 128 | 1 | 0 | 0 | 1.05667 |
| undulating | links | 0 | 128 | 1 | 0 | 15 | 1.05334 |
| undulating | links | 1 | 128 | 1 | 0 | 16 | 1.05667 |

Bilan : **1 536 comparaisons**, 4 trajets perdus, 44 routes supplémentaires et 55 différences de nombre d’actions. Zéro résultat mal formé et zéro statut inattendu ; un refus `noPath` reste compté dans les trajets perdus. Codes de sortie : dungeon/walk = 0, dungeon/links = 0, nav_test/walk = 0, nav_test/links = 0, undulating/walk = 1, undulating/links = 1.

| Scène | Triangles initiaux | Triangles retirés | Tuiles actives à la publication de l'édition | Tuiles reconstruites par l'édition |
|---|---:|---:|---:|---:|
| dungeon | 10 133 | 55 | 23 | 4 |
| nav_test | 1 612 | 19 | 27 | 4 |
| undulating | 5 202 | 18 | 49 | 2 |

Ces compteurs viennent du résultat de synchronisation ; les requêtes attendent
ensuite la fin du raffinement. Le compteur initial de reconstructions peut
excéder les tuiles actives car il
inclut des tentatives ne publiant aucune tuile navigable. Le test exige que
l'édition reconstruise moins de tuiles que le nombre restant actif.

Les échecs `undulating` concernent notamment la requête native
`(5006.31, 5073.35, 1.41189)` → `(5030.01, 5007.05, -0.45478)`, avant et après
édition : `ground surface path contains an unsupported vertical discontinuity`.
Le contrôle vient de l'extraction du chemin Ground et reste actif. Les coordonnées
affichées sont arrondies ; le rejeu exact utilise le mesh, le seed et le protocole.
Les routes supplémentaires affichent, dans ces logs, un corridor monolithique
qui n'atteint pas le goal. Leur validité doit être vérifiée avant d'en déduire
un avantage du streaming. La comparaison du nombre d'actions ne vérifie ni leurs
endpoints, ni leur support physique, ni leur exécution.

Les probes locaux complémentaires de marche de 1 m et trou de 2 m sur une couture
échouent encore avec actions : `debt.md`, STREAM-001. Ils restent distincts de ce
corpus amont. Le fichier historique `.btscase` est absent de cette machine.

## Suites et mémoire

- **75/75 tests natifs complets**, dont le donjon externe de 256 comparaisons,
  les coutures continues, sols superposés et passages séparés ; 49,44 s au total.
- **31 tests Java/Minecraft sur l'ABI native rejoués** : 14 replay et 17 navigation.
  Les 35 tests Java inchangés (13 navigation, 22 testkit) et la compilation stricte
  Java 25 sont réutilisés depuis le cache Gradle ; l'architecture est revalidée.
- **Suite complète Java ABI passée**, dont le sweep de retrait mémoire :
  121 refus de budget, 364 acceptations.
- **Valgrind 3.22** : tests de portails et donjon complet avec 4 paires / 16
  comparaisons, raffinement et édition ; zéro erreur, zéro octet retenu à la fin,
  aucune suppression. Cela ne constitue pas un plafond de mémoire du processus.
- Clang-tidy 22 sur les trois unités C++ modifiées/ajoutées : aucun diagnostic ;
  clang-format 22 sur 499 fichiers : conforme. Les gates d'architecture natives
  passent ; le scan des marqueurs de dette couvre 789 sources de production,
  sans être un audit sémantique complet de toute la dette.

Le CTest enregistré couvre le donjon. L'audit des trois scènes est exécuté
explicitement et conserve un code d'échec pour `undulating` ; il n'est pas déclaré
vert au motif que les 75 tests par défaut passent.

## Benchmark existant à 250 000 triangles

`native/benchmarks/ground_streaming_benchmark.cpp` inchangé, 128 tuiles et 32
requêtes longues ; même bibliothèque Debug, lanceurs compilés avec GCC `-O2`.
Avant : ancien générateur de `34fc2d35`. Après : correctif final avec coalescence.
Une exécution par variante, sur la même machine ; les chiffres sont indicatifs,
sans intervalle statistique ni revendication de gain.

| Mesure | Avant | Après |
|---|---:|---:|
| Publication cold, ms | 154,422 | 163,021 |
| Attente de raffinement, ms | 147,027 | 152,692 |
| Synchronisation warm, ms | 72,320 | 71,980 |
| Synchronisation dirty, ms | 180,709 | 189,298 |
| Requête moyenne, ms | 94,223 | 96,481 |
| Tuiles reconstruites warm / dirty | 0 / 1 | 0 / 1 |
| Points du trajet | 1 140 | 1 140 |
| Checksum des 32 requêtes | 38 496 | 38 496 |

La première version séparant toutes les facettes, sans coalescence, régressait
à environ 239 ms/requête et échouait sur le test des coutures continues. Elle a
été corrigée avant validation. Le correctif final ajoute une copie du terrain
détaillé lors de la publication ; les chiffres ci-dessus ne ferment pas les
objectifs Release de latence (< 20 ms) ni le suivi des pics mémoire.

## Traces locales de cette exécution

Les logs générés restent dans `build/`, hors du commit :
`ground-detail-dungeon-before.log`, `ground-detail-corpus-*-*.log`,
`ground-detail-final-native-tests.log`, `ground-detail-final-java-tests.log`,
`ground-detail-java-abi.log`, `ground-detail-valgrind{,-corpus}.log`,
`ground-detail-stress-final-{before,after}.log`, `ground-detail-tidy.log` et
`ground-detail-format.log`. Les données amont, le test, les commandes et les
résultats compacts de ce document sont versionnés.
