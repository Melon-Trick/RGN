# Ground actions aux coutures — validation du 8 septembre 2026

Ce lot corrige le trou de 2 m et la marche de 1 m du registre STREAM-001, puis
conserve les actions jusqu'au `MotionPlan`. Il ne ferme pas la parité générale,
la certification corporelle ou la physique Minecraft. Le [rapport précédent](ORIGIN_VALIDATION.md)
conserve les résultats historiques de `aead1dd1`.

## Correction et régression causale

Trois mécanismes sont nécessaires ensemble :

1. `tileBorder` est un minimum. Avec les links activés, le stream capture au moins
   `maximumJumpDistance + 2 × (ceil(agentRadius / coarseCell) + 1) × coarseCell`, où
   `coarseCell = cellSize × coarseCellScale`. Les deux supports restent disponibles
   après érosion. Le halo passe de 2 à 6 m dans les fixtures et à environ 6,4 m dans
   le corpus. Cette borne est conservative ; elle n'est pas une preuve de minimalité.
2. Les endpoints réellement attachés d'un link qui traverse ou touche la couture
   permettent un relais au même point dans le recouvrement, seulement si les deux
   providers valident exactement son support XYZ à la tolérance numérique existante.
   Le relais ne porte aucune action ; le provider conserve l'exécution dirigée de son
   propre link, sa source, sa référence et ses extrémités. Aucun point n'est inventé
   au milieu du vide et aucun candidat rejeté n'est utilisé.
3. L'extracteur de chemin émet explicitement takeoff et landing des point-portals
   sélectionnés. Leur intersection 2D dégénérée pouvait omettre le marqueur lorsque
   l'action était colinéaire au trajet. Les contrôles verticaux restent inchangés.

Le test actuel lié à **l'extracteur de `aead1dd1`**, avec le reste du correctif,
échoue : quatre variantes de trou sont annoncées réussies avec zéro action ; les
quatre variantes de marche et les quatre descentes à sens unique sont refusées
pour discontinuité verticale. Le nouveau test passe avec l'extracteur corrigé.
Log local : `build/ground-action-stream-kernel-before.log` (sortie 1).
Le petit test direct du kernel couvre aussi les modes sans crossings, area/all
crossings, les deux sens et le buffer tronqué ; à lui seul il ne reproduit pas le
bug complet, contrairement au test streamé ci-dessus.

`ground-streaming-actions` effectue **64 comparaisons monolithique/streaming** :
trou, marche, chute à sens unique et links désactivés ; axes X/Y, coordonnées positives
et négatives, aller/retour, puis retrait local éloigné du trajet. Les 40 requêtes
atteignables gardent chacune une action, les 24 interdites restent sans chemin.
Chaque action correspond à une cellule sélectionnée avec source, référence et
endpoints exacts. Son passage en `MotionPlan` garde ces valeurs et les indices de
fin/début des feuilles de part et d'autre. Le nombre total de feuilles n'est pas
forcé : une union de surfaces non certifiée conserve les feuilles locales.

Les 32 synchronisations inchangées reconstruisent zéro tuile. Les éditions restent
locales. Deux refus du budget de références, avec une configuration valide, conservent
la révision et le trajet publié. Le halo élargi reste soumis aux limites existantes
de partition, de tuiles, de références et de cellules ; une configuration qui dépasse
ces limites ne peut pas être déclarée construite avec succès.

## Corpus externe

Les trois meshes amont intacts, le profil, les 64 paires seed 42, les deux sens et
l'édition sont ceux du [README](README.md). Le contrôle structurel est renforcé :
chaque cellule d'action sélectionnée doit avoir son marqueur ordonné avec identité
et endpoints exacts, et chaque marqueur doit correspondre à une cellule. Le contrôle
indépendant du support des origines est conservé.

Chaque ligne représente 128 comparaisons.

| Scène | Mode | Phase | Succès mono | Perdus | Extras | Actions | Ratio max |
|---|---|---:|---:|---:|---:|---:|---:|
| dungeon | walk | 0 | 98 | 0 | 4 | 0 | 1.02845 |
| dungeon | walk | 1 | 48 | 0 | 2 | 0 | 1.04549 |
| dungeon | links | 0 | 98 | 0 | 0 | 0 | 1.0757 |
| dungeon | links | 1 | 48 | 0 | 2 | 0 | 1.0757 |
| nav_test | walk | 0 | 46 | 0 | 8 | 0 | 1.04143 |
| nav_test | walk | 1 | 46 | 0 | 8 | 0 | 1.12433 |
| nav_test | links | 0 | 47 | 0 | 6 | 7 | 1.02109 |
| nav_test | links | 1 | 47 | 0 | 6 | 7 | 1.02109 |
| undulating | walk | 0 | 128 | 0 | 0 | 0 | 1.05334 |
| undulating | walk | 1 | 128 | 0 | 0 | 0 | 1.05667 |
| undulating | links | 0 | 128 | 0 | 0 | 16 | 1.03508 |
| undulating | links | 1 | 128 | 0 | 0 | 15 | 1.03508 |

**1 536 comparaisons, zéro trajet perdu, zéro résultat mal formé, zéro origine hors du support détaillé et zéro statut inattendu.** Les six exécutions terminent avec une sortie 0. 36 succès supplémentaires et 45 différences de nombre d'actions subsistent, contre 44 et 55 dans l'audit précédent.

« Actions » compare le nombre d'actions quand les deux recherches réussissent ;
ce n'est pas une exigence que deux corridors différents utilisent le même link.
Les cellules sélectionnées et leurs marqueurs sont contrôlés séparément pour chaque
résultat. Les succès supplémentaires, les différences de choix et de longueur
restent à examiner géométriquement et physiquement.

## Preuves visuelles

Les [trois images et captures numériques](evidence/README.md) montrent terrain,
navmesh, corridors des résultats et actions. Deux scènes minimisées complètent
le terrain externe intact. Les cordes roses relient les endpoints ; aucune parabole
ou exécution physique n'est inventée. L'export optionnel et le renderer sont versionnés.

## Autres validations et coûts

- **78/78 tests natifs passés**, dont les trois régressions externes, en 409,83 s.
  Le cas `undulating-links` prend 409,80 s ; ce temps de test comprend builds,
  raffinement et 56 comparaisons, pas seulement une requête.
- Suite complète Java ABI passée : notamment 121 refus et 364 acceptations dans le
  sweep mémoire de retrait. Les **31 tests Minecraft ABI** sont rejoués (14 replay,
  17 navigation), zéro échec/erreur/ignoré ; architecture revalidée, Gradle terminé
  en 2 min 12 s. Les compilations Java inchangées sont réutilisées.
- **Valgrind 3.22 sur Ground** : 4 347 allocations/libérations, aucun bloc retenu,
  zéro erreur et aucune suppression. Ce n'est pas un plafond mémoire global.
- Clang-tidy 22 : les sept unités C++ first-party touchées passent après correction
  des includes directs et des conversions des tests ; le kernel dérivé conserve
  ses règles de format séparées. Format vérifié sur **501 fichiers**, scan des
  **789 sources de production** sans marqueur de dette explicite. Le scan ne clôt
  pas l'audit sémantique de la dette.

Le benchmark existant `ground_streaming_benchmark.cpp` a aussi été rejoué :
**250 000 triangles, 128 tuiles, 32 recherches longues**, 1 140 points et checksum
38 496, identiques au rapport précédent. Ce scénario a les links désactivés ; il
ne mesure donc pas le coût des nouvelles actions aux coutures. Bibliothèque Debug,
lanceur GCC `-O2`, un seul passage pendant d'autres tests : pas de conclusion p95
ou de gain de performance.

| Mesure du scénario 250k | Résultat |
|---|---:|
| Publication cold | 183,325 ms |
| Attente de raffinement | 207,069 ms |
| Synchronisation warm | 78,049 ms |
| Tuiles reconstruites warm | 0 |
| Synchronisation dirty | 207,334 ms |
| Tuiles reconstruites dirty | 1 |
| Requête moyenne (32) | 101,652 ms |

Le halo augmente la géométrie dupliquée et les endpoints augmentent le graphe de
recherche. Sur `undulating`, l'édition reconstruit quatre tuiles avec links au lieu
de deux dans l'audit précédent ; le mode walk conserve deux tuiles. Les captures
et la vérification d'identité ne prouvent pas une équivalence de performances.
La recherche sur le corpus avec links est coûteuse ; aucune accélération ni cible
latence/RSS n'est revendiquée. Il reste à mesurer et réduire ce coût sans supprimer
de passage ni relâcher les vérifications physiques.

Environnement natif : Ubuntu 24.04 WSL2 ARM64, GCC 13.3, CMake 3.28.3, bibliothèque
Debug, JDK 25. WSL a dû être redémarré sans droits administrateur pendant ce lot ;
les résultats cités sont ceux des exécutions terminées. Pas de validation de DLL
Engine Windows, de performance Release cible ni de parcours Minecraft en jeu.
Le `.btscase` historique reste absent de cette machine.
