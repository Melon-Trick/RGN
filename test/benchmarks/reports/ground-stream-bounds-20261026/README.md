# Identité du cache et bornes raster Ground

26 octobre 2026, base `730574c2`, STREAM-001 / ARCH-001 / REG-002.
Le cache réutilisait un maillage lorsque triangles et configuration étaient
identiques, même si les bornes de construction avaient changé. Une nouvelle
origine verticale change pourtant les projections quantifiées ; la borne haute
appartient aussi au champ publié. Le correctif inclut les six coordonnées dans
l'identité existante, avant détection des tuiles modifiées.

Il ajoute O(1) temps par tuile, O(1) espace auxiliaire, sans allocation ni stockage
retenu supplémentaire. La capture garde son coût et ses quotas ; aucune réduction
asymptotique ou amélioration CPU n'est revendiquée. Le commentaire propriétaire
délimite les coûts exclus et conserve les hypothèses du hash existant.

## Cinq catégories vérifiées

| Catégorie | Preuve conservée et portée |
| --- | --- |
| Contre-exemple rouge / vert | Trois partitions × deux échelles grossières (1 / 1,5) × deux translations × deux producteurs de géométrie × trois changements de bornes = 72 variantes par OS. Avant : 72 défauts d'invalidation et 72 écarts avec un stream neuf, sans échec des baselines. Après : les bornes et routes aller/retour concordent avec le stream neuf. Le témoin de borne basse vérifie que la projection change réellement. |
| Publication, cache et mises à jour partielles | 72 refus au quota de cellules conservent ancienne génération et route ; reprise seulement sur appel explicite. Chaque répétition identique garde révision, graphe et zéro publication. 24 variantes partielles remplacent une seule tuile, gardent les autres routes et permettent une répétition sans reconstruction. Avant : ces 24 remplacements locaux échouaient. |
| Contrats historiques et ports | 24 contrats Ground par OS ; les 72 mutations d'intention et 24 grants antérieurs restent passants. Neuf contrats de ports puis Gradle `check`, `nativeTest`, `build`, `verifyPublication` par OS, avec les mêmes arbres SDK et caches. ABI 1.139 et baseline numérique 164 inchangées. |
| Revue, mémoire et cartes externes | Deux unités clang-tidy propres. Memcheck sur la fixture complète : 572 871 allocations/libérations, zéro erreur et zéro octet vivant ; 744 267 318 octets **cumulés**, pas un pic RSS. Dungeon, nav_test et undulating, marche/actions, éditions et deux sens : 1 536 comparaisons, 281 073 points, douze résumés exactement égaux au lot d'intention ; zéro point hors support/orphelin. L'observateur omet le batch physique, comme la référence. |
| Non-régression mesurée | Vingt objets de workload identiques ; dix-neuf ELF identiques, seul streaming change. Les 21 gardes absolus et huit triplets référence/candidat/contrôle passent, métriques strictes et seuils inchangés. Médiane interne : référence 171,585 ms, candidat 170,8645 ms, contrôle 170,817 ms ; maximum candidat 174,647 ms sous 320. Série unique, aucune qualification d'horloge globale ni gain CPU robuste déduit. |

![Assertions natives en défaut avant et après](bounds.png)

Les barres comptent des assertions aux portées recouvrantes, pas des scénarios
indépendants : 72 variantes complètes et 24 partielles par OS. Le rouge Windows
compile correctement le nouveau test contre la production antérieure ; les
trois familles affichées sont à zéro après correctif sur Windows et Linux.

## Composition et limites

L'intention acceptée reste capturée avant callbacks. `partition` prépare les
`TileInput` privés ; triangles, bornes et configuration déterminent leur identité.
Les résultats typés, budgets et transaction du propriétaire existant conservent
leur frontière d'admission. Aucun nouveau moteur, interface concurrente, mode,
réglage ou autorité d'exécution n'est ajouté. Aucun chemin n'est remplacé ; le
correctif complète l'identité du chemin conservé.

Ce lot ne stabilise pas encore l'origine raster entre synchronisations. Le
propriétaire du repère retenu, les captures par résolution sous quotas, les
contre-exemples de projection/actions et l'admission corporelle restent ouverts.
La comparaison avec un stream neuf qualifie le contrat actuel de bornes ; elle
ne constitue pas une certification physique. `remaining` : 122 validées,
100 ouvertes sur 222 ; aucun ticket global fermé artificiellement.

## Reproduction et rétention

`evidence.zip` conserve sources avant/après, recettes, politiques, logs et reçus ;
`qualification.json` donne les identités et mesures. Vérifier sans reconstruire :

```sh
python test/benchmarks/reports/ground-stream-bounds-20261026/verify.py --check-source
```

Le ZIP conserve 3 356 255 octets bruts en 255 678 octets. Le renderer est relançable
avec Matplotlib ; l'image a été inspectée. La référence streaming courante reste
identifiée dans le reçu. Les SDK, caches, références encore actives et changements
utilisateur sont préservés ; le retrait des seuls scratchs fermés est détaillé
dans `cleanup.json` : 12 424 063 octets Windows et 11 866 377 octets Linux logiques,
incluant l'ancienne référence streaming remplacée après comparaison passante.
Aucune diminution du VHD ni du stockage produit n'est déduite.
