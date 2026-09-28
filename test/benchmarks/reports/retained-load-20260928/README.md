# Routes partagées en charge et support Ground — 28 septembre 2026

Deux erreurs de support découvertes sur le corpus Recast externe sont corrigées
dans le noyau Ground commun aux requêtes ordinaires et retenues. Aucun quota ni
tolérance n'est élargi. PLAN-001 et STREAM-001 restent ouverts.

## Défauts reproduits

- Undulating, monde original, sens inverse : le point 60 conservait une hauteur
  interpolée avant son arrondi XY. Son erreur sur le triangle détaillé était de
  **2,09258 mm**, au-delà du contrôle de **1 mm**. La certification recalcule
  maintenant la hauteur au XY final, même lorsqu'il appartient déjà au triangle.
- Undulating modifié : le départ pouvait rester juste hors du triangle après
  `closestPointOnPoly`. Il passe maintenant par la même réparation bornée à quatre
  ULP que les autres points. L'exemple se déplace d'une ULP en X (0,48828125 mm).
  Ce second défaut affectait aussi la recherche ordinaire.

Les captures et échecs avant correction sont conservés dans l'archive. Le test
bas niveau d'interpolation essayé pendant le diagnostic passait déjà : il ne
constitue pas la régression et n'a pas été ajouté au code. Les deux campagnes
`retained-load` reproduisent réellement les défauts avant correction.

![Hauteur sur le triangle](height.png)
![Support du départ](origin.png)

Les exports à neuf chiffres sont reconvertis en float32 avant les mesures des
images : une interpolation directe des décimales aurait affiché 2,106 mm.
Les axes du zoom du départ sont en millimètres, à la même échelle en X et Y.

## Campagne de charge

`beyond-the-stars.retained-load OBJ CSV 64|256` compare les recherches ordinaires
avec les routes d'un champ partagé. Dungeon et Undulating, Ground et Volume,
LPA* et D* Lite, deux distributions inversées avec deux objectifs, avant/après
suppression réelle de triangles, lots de 1, 16, 64 et 256 requêtes. Le changement
de monde répare une copie indépendante du contexte existant.

Les deux cas CTest utilisent 64 (2 592 requêtes). L'exécution à 256 compare
**10 784 demandes**, dont **10 320 succès** et **464 refus identiques** à la
recherche ordinaire. Les composantes déconnectées et projections refusées ne
deviennent pas artificiellement des succès. Seize champs réutilisent leurs coûts
après modification. Ground vérifie indépendamment le support discret à 1 mm ;
Volume vérifie les segments et le rayon du corps. Ce n'est pas une simulation
physique de foule ni une preuve continue du corps Ground.

![Mesures des lots](throughput.png)

Sur les groupes de 256, moyennes des huit configurations par domaine/corpus :

| Corpus / domaine | Recherche ordinaire | Champ déjà calculé |
| --- | ---: | ---: |
| Dungeon Ground | 8,944 ms | 9,124 ms |
| Undulating Ground | 24,880 ms | 26,253 ms |
| Dungeon Volume | 668,671 ms | 72,461 ms |
| Undulating Volume | 349,493 ms | 87,378 ms |

Mesures descriptives d'une campagne Windows ARM64 Release, sans promesse de gain
sur toute carte. L'ordre ordinaire/retenu alterne par requête. La capture initiale
ou réparée est mesurée séparément : 50–69 ms sur Dungeon Volume, 24–31 ms sur
Undulating Volume. Le build du monde et la certification externe sont exclus des
temps de requête. Le champ ne montre pas de gain Ground sur ces petits graphes.

Les allocations scalaires cumulées sont mesurées avec le probe existant, lié au
test seulement : jusqu'à **37,23 Mo** pendant le calcul d'un champ et **17,20 Mo**
pendant sa copie. Ce ne sont ni un pic mémoire ni le RSS ; elles motivent le
partage des topologies immuables dans le lot suivant. Le ledger global en octets
et les grands volumes adaptatifs restent ouverts.

## Validation retenue

- Suite Windows complète : **241/241** tests natifs, contrats Python, Java et
  publication réussis en **418 s**, dont **12,71 s** de compilation.
- Trois unités modifiées passent clang-tidy ; `git diff --check` passe.
- Audit de duplication : les trois anciens clones d'imports Java sont inchangés.
  Le seuil brut zéro de jscpd échoue donc toujours ; aucun nouveau clone détecté.
- Comparaison de cinq benchmarks historiques Ground/Engine contre la référence
  `209a4af3a514762160d77ccf999a72b601411df9`, huit alternances et contrôles de
  référence, seuils inchangés. Les rapports détaillés sont dans l'archive.

L'archive et son manifeste conservent les sources modifiées, commandes, journaux,
CSV, captures avant/après et résultats. L'ABI reste **1.112**. Les réservations
avec interruption d'actions, les formations maintenues/CBS physiques, les mesures
de foule et le GPU restent à terminer ; ce lot ne clôt aucun de ces points.
