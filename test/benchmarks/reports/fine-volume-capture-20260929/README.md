# Capture des grands volumes fins — 29 septembre 2026

Windows ARM64, Release Clang 23, même bibliothèque et même workload pour les deux rôles. La référence remplace seulement la capture par celle de `ec298058`. Huit alternances, échauffements et contrôles de référence du framework natif ; seuils temporels inchangés.

| Volume demandé / édition | Avant (ms) | Après (ms) | Gain |
| --- | ---: | ---: | ---: |
| 8 / non | 0.4105 | 0.3312 | 19.3 % |
| 8 / oui | 0.2718 | 0.2092 | 23.0 % |
| 24 / non | 13.3460 | 10.2163 | 23.5 % |
| 24 / oui | 12.6415 | 9.7308 | 23.0 % |
| 64 / non | 214.1155 | 159.2490 | 25.6 % |
| 64 / oui | 214.6910 | 158.2155 | 26.3 % |

La demande 24 est normalisée en 32³ cellules par Volume. Le grand cas contient 262 144 cellules adressables. Chaque cellule est certifiée une fois pour le dégagement du corps ; chaque arête conserve ses validations de filtre, coût et diagonale. Le test compare indépendamment tous les voisins et leur ordre avec l’énumération ordinaire.

Le budget du test est de 512 Mio. Les graphes retournent toutes leurs allocations comptabilisées lors de leur destruction ; une limite de 1 octet refuse sans graphe. Le journal avant correction conserve l’exception non traduite. Les journaux de lots conservent aussi les autres échecs, qui ne sont pas couverts par cette clôture locale.

`comparison.json` est la sortie brute du diagnostic : `diagnostic_passed=true` valide ses comparaisons, tandis que `passed=false` reste la valeur initiale de Report hors campagne globale. `summary.json` donne la portée exacte ; aucun verdict global du projet n’est déduit de ce diagnostic.

Les postes hors buffers retenus et la capture initiale O(V) restent explicitement ouverts. La correction des refus mémoire directs est également appliquée à Ground et contrôlée sur les deux corpus Recast dans le lot GPU, distinct de ce commit.

Sources du probe et de la référence, commandes de compilation et empreintes sont conservées. Aucun seuil historique n’est changé.

![Mesures de capture](capture.png)
