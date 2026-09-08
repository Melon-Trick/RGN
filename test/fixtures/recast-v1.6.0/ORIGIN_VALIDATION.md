# Ground origin projection — validation du 8 septembre 2026

Ce lot corrige le refus vertical restant après `f67d25e9`. Il ne ferme pas la
parité générale des routes, les coutures traversées par une action ni la physique
Minecraft. Le [rapport précédent](VALIDATION.md) conserve l'audit historique.

## Cause et correction

La paire 13 du seed 42 sur `undulating.obj` reproduit le refus, dans le sens
`(5006.30615, 5073.35254, 1.41188693)` → `(5030.01, 5007.05, -0.45478)`.
Le segment local du streaming vise le portail `(5008, 5066.83105, -1.17887449)`.
Les coordonnées de ce texte sont arrondies ; le mesh et le seed donnent le rejeu exact.

| Étape | Hauteur native Z |
|---|---:|
| Projection initiale sur le polygone détaillé | 3,60645247 m |
| Départ rabattu par le funnel sur le bord simplifié | 2,1250968 m |
| Premier échantillon sur le terrain détaillé | 3,54595947 m |

Le contrôle de marche de 1,3 m rejetait le saut artificiel entre les deux dernières
lignes. Le provider reprojette maintenant l'origine sur le même polygone détaillé
après le funnel, avant estimation et échantillonnage. La primitive du kernel garde
son contrat documenté de hauteur simplifiée. Aucun seuil de montée, de projection
ou d'action n'est assoupli, et aucun fallback monolithique n'est ajouté.

Coût : une projection sur la première cellule, proportionnelle à ses triangles
détaillés, et trois floats sur la pile ; aucune nouvelle allocation. Les refus de
projection restent explicites. Les endpoints ordonnés des actions ne sont pas modifiés.

## Régression externe et support des origines

Les deux CTest `ground-corpus.undulating-{walk,links}` utilisent 14 paires, seed 42,
dans les deux sens, après raffinement puis édition locale : 56 comparaisons par
mode. Le mesh externe complet conserve ses 5 202 triangles initiaux et ses 49 tuiles.
La phase d'édition retire 18 triangles et reconstruit deux tuiles à la publication.

Le même test avec le provider de `f67d25e9`, lié à la place du nouveau provider,
échoue en mode walk : un trajet perdu sur 28 comparaisons dans chaque phase.
Le rejeu ciblé corrigé réussit dans les deux phases. Les régressions permanentes
conservent aussi les 13 paires précédentes et tous les sens inverses.

Le test de corpus vérifie désormais les origines de tous les résultats réussis par
interpolation barycentrique indépendante des triangles détaillés retenus dans les
snapshots. Il autorise 1 mm en hauteur et 1e-5 aux frontières barycentriques, sans
ajouter la bande de rasterisation. Ce contrôle du premier point ne certifie pas
toutes les cordes, le gabarit, les trajectoires d'actions ou l'exécution physique.

## Audit complet

Même profil, géométrie, points et protocole que le [rapport précédent](VALIDATION.md),
64 paires par scène et par mode. Chaque ligne représente 128 comparaisons.
« Actions » compare les nombres d'actions lorsque les deux recherches réussissent,
pas leur identité. Le ratio est le maximum longueur streaming / monolithique pour
une référence > 1 m, avec plancher à 1.

| Scène | Mode | Phase | Succès mono | Perdus | Extras | Actions | Ratio max |
|---|---|---:|---:|---:|---:|---:|---:|
| dungeon | links | 0 | 98 | 0 | 4 | 2 | 1.02845 |
| dungeon | links | 1 | 48 | 0 | 2 | 0 | 1.04549 |
| dungeon | walk | 0 | 98 | 0 | 4 | 0 | 1.02845 |
| dungeon | walk | 1 | 48 | 0 | 2 | 0 | 1.04549 |
| nav_test | links | 0 | 47 | 0 | 8 | 11 | 1.04143 |
| nav_test | links | 1 | 47 | 0 | 8 | 11 | 1.12433 |
| nav_test | walk | 0 | 46 | 0 | 8 | 0 | 1.04143 |
| nav_test | walk | 1 | 46 | 0 | 8 | 0 | 1.12433 |
| undulating | links | 0 | 128 | 0 | 0 | 15 | 1.05334 |
| undulating | links | 1 | 128 | 0 | 0 | 16 | 1.05667 |
| undulating | walk | 0 | 128 | 0 | 0 | 0 | 1.05334 |
| undulating | walk | 1 | 128 | 0 | 0 | 0 | 1.05667 |

Bilan : **1 536 comparaisons, zéro trajet perdu, zéro origine hors du terrain détaillé, zéro résultat mal formé et zéro statut inattendu**. 44 routes supplémentaires et 55 différences de nombre d'actions subsistent. Les six exécutions retournent 0. Les quatre refus verticaux de l'audit précédent sont éliminés.

Les succès supplémentaires du streaming et les différences d'actions/longueur
restent à examiner géométriquement et physiquement. Les probes de marche de 1 m
et trou de 2 m sur une couture restent ouverts dans STREAM-001. Le `.btscase`
historique reste absent de cette machine.

## Autres validations

- **77/77 tests natifs**, dont trois tests de corpus, en 196,45 s. Les scénarios
  existants de marche infranchissable, sauts, chutes et endpoints d'actions passent.
- **Suite complète Java ABI passée**, dont 121 refus et 364 acceptations dans le
  sweep de retrait mémoire ; **31 tests Minecraft ABI rejoués** (14 replay,
  17 navigation), aucun échec/ignoré, architecture revalidée. Les compilations Java
  inchangées sont réutilisées depuis le cache Gradle.
- **Valgrind 3.22 sur la suite Ground** : zéro erreur, zéro octet retenu à la fin,
  aucune suppression. Ce résultat ne constitue pas un plafond mémoire global.
- Clang-tidy 22 sur les deux unités C++ modifiées : aucun diagnostic ; format de
  499 fichiers vérifié ; scan de 789 sources sans marqueur de dette explicite.
  Ce dernier scan ne constitue pas un audit sémantique de toute la dette.

Benchmark existant `ground_streaming_benchmark.cpp` inchangé, 250 000 triangles,
128 tuiles, 32 requêtes longues. Avant : exécutable conservé de `f67d25e9` ; après :
correctif actuel. Bibliothèque Debug, lanceurs GCC `-O2`, une exécution par variante.
L'audit externe tournait en parallèle ; aucune conclusion statistique de performance
n'est tirée de cette paire de mesures.

| Mesure | Avant | Après |
|---|---:|---:|
| Publication cold, ms | 172,823 | 169,651 |
| Attente de raffinement, ms | 168,478 | 174,202 |
| Synchronisation warm, ms | 75,160 | 75,106 |
| Synchronisation dirty, ms | 194,130 | 194,268 |
| Requête moyenne, ms | 100,136 | 101,737 |
| Tuiles reconstruites warm / dirty | 0 / 1 | 0 / 1 |
| Points du trajet | 1 140 | 1 140 |
| Checksum des 32 requêtes | 38 496 | 38 496 |

Environnement : Ubuntu 24.04 sous WSL2 ARM64, Linux 6.6.87.2, GCC 13.3, CMake 3.28.3,
bibliothèque Debug, JDK 25. Aucune validation de DLL Engine Windows, de performance
Release cible ou de parcours Minecraft en jeu n'est déduite de ces tests.

Les logs locaux restent hors commit dans `build/ground-vertical-*` : diagnostics
`before`, `diagnostic`, `after`, test `regression-before`, audit `corpus-*`, suite
`native-tests`, contrôles `java-abi`, `minecraft-tests`, `valgrind`, `tidy`, `format`
et benchmark `stress-*`. Les scènes amont intactes, le test, les commandes du
[README](README.md) et les résultats de ce document sont versionnés.
