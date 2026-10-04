# CBS : coûts de paires, exclusion radiale et cache séparés

Lot du **4 octobre 2026**, ARCH-001 / PLAN-001, référence `9f9be908`.
Extraction sans changement de comportement : la composition à routes fixes
emprunte départs, objectif et conflit initial ; le noyau radial reçoit les
options validées ; la mémorisation dépend du contrat de stratégie. Le choix
canonique est dans `reservation_pair_cost_bounds.h`, aucun choix d’algorithme
dans le cache. Implémentations statiques dans leurs unités `cbs/`, noyaux et
services partagés. Les types de stratégie sont substituables, aucune copie
de l’algorithme dans C, Java ou Studio.

Le quantum de coût doit être positif et commun aux participants, en unités
d’arrivée. La borne relaxe les trous unaires ultérieurs et autres exclusions ;
sa complétude ne prouve pas un optimum global réalisable. Seul noPath complet
exclut toute la fenêtre. Priorité du premier côté, plafonds partiels, ordre
des départs et annulation restent exacts. Stratégie possédée par valeur,
contexte emprunté pendant l’appel, owner query-local sans callback retenu.
La politique intégrée vide n’ajoute pas de stockage mesuré dans ce build.

## Cinq catégories

1. **Contrats/substitution** : 32 cas de composition et 32 de mémorisation,
   ordre et routes basses/hautes, départ absent, plafonds, géométrie libre,
   kernel injecté, annulation des deux départs et avant le travail. Stratégie
   scalaire injectée sans contexte géométrique : valeur/noPath/partiel,
   reprise après exception, absence de publication partielle, un read payé,
   priming sans relecture, quota nul et refus d’allocation. Contrat historique
   complet conservé : supports, phases physiques, optima/minima et identités.
2. **Anciens consommateurs et parité** : CBS 11/11, Recast/catalogues 18/18
   (mondes édités, deux sens), coordination 35/35, suite Java FFM, Javadoc et
   publication Maven. Quotas physiques 72, optima fixes/catalogues larges et
   Engine rejoués. Aucun mode public ni ABI ajouté.
3. **Studio/ressources** : dix replays sur la bibliothèque finale, quatre
   originaux plus ordre/corps/rotation-translation. Tous les résultats non
   temporels, routes, coûts, arrivées, sécurité, contrôles, admissions et pics
   sont exactement conservés ; dix gardes mémoire initiaux passent. Les deux
   12 arrivent, huit 24 restent refusés au million, sans impossibilité certifiée.
4. **Comparatifs mesurés** : 21 contrats historiques et 21 comparatifs
   contrôlés passent ; huit catalogues physiques supplémentaires utilisent
   le même objet de test avec les deux bibliothèques, comptes exacts et contrôle
   stable sur huit tours. Médianes 386.61 →
   385.21 ms. Aucun gain CPU revendiqué.
   Seuils, workloads et budgets inchangés ; ce n’est pas `native-all`.
5. **Architecture/intégrité** : lint strict sur trois consommateurs, gardes
   du dépôt, sources main/WSL et SHA vérifiés. Même bibliothèque dans Studio
   et les deux campagnes temporelles. Complexité auparavant 33 : composition
   **4**, kernel radial **14**, cache **4** ; moteur 22 et scheduler 11 conservés.
   Le kernel départ **38** et l’audit transversal restent ARCH-001/PLAN-001.

| Scène | Contrôles exacts | Admissions exactes | Pic scratch exact (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 719643 | 907 | 3719168 |
| catalog-12-volume-True | 168400 | 53 | 2955616 |
| catalog-24-volume-False | 1000000 | 358 | 5970168 |
| catalog-24-volume-True | 1000000 | 189 | 5649200 |
| catalog-24-volume-False-mixed | 1000000 | 548 | 6744416 |
| catalog-24-volume-False-order | 1000000 | 357 | 5954768 |
| catalog-24-volume-False-transform | 1000000 | 350 | 5850864 |
| catalog-24-volume-True-mixed | 1000000 | 425 | 6576320 |
| catalog-24-volume-True-order | 1000000 | 199 | 5690376 |
| catalog-24-volume-True-transform | 1000000 | 218 | 5714560 |

![Comparaison native mesurée](native-comparison.png)

Bleu : référence ; vert : intégré. Échelle commune et mêmes comptes natifs dans
les deux sens ; les durées sont le processus des huit catalogues, pas Studio.
Physique hôte `not_simulated`. Les essais de
[bandes payées](../cbs-band-reuse-rejected-20261004/README.md) et
[scalaire en cache](../cbs-cached-support-rejected-20261004/README.md) restent
rejetés ; l’extraction n’intègre aucun de ces comportements.

Prochaine action : mesurer les collisions entre scalaires et minima agrégés,
les certificats complets/partiels recalculés sur les dix scènes actuelles,
avant nouveau stockage ou sondage. PLAN-001 et ARCH-001 restent ouverts.

## Preuves et rejeu

Linux x86_64, Clang 22.1.8 Release/libstdc++13, CMake 3.28.3/Ninja 1.11.1,
JDK 25 ; CPU, Studio/Ground/avoidance/Jolt actifs, Vulkan/LAB/profiling désactivés.
Checkout WSL `c738208ce6e18a2b83eb3d1b52e892d73479ad5f`, sources synchronisées.
Rapports vivants Linux `/tmp`, archivés après clôture.
[evidence.zip](evidence.zip) : **902 entrées**,
**2756834 octets**, SHA-256 `914251306406e4e5cac989b518f5f05bae4c61e69bbaeb10c55f507a374942d9` ; relecture ZIP
conforme. [Manifest](manifest.json), [mesures](summary.json), [gardes](guards.json).
Les étapes initiales et leur revue sont conservées ; la qualification finale
utilise les sources intégrées et binaires aux SHA retenus.

Extraire les producteurs, adapter les chemins ; sur la référence `9f9be908`,
appliquer les sources `integrated/`, réutiliser le build configuré et lancer
`tools/test/development.py` pour les trois scopes. Gradle `nativeTest` réutilise
sa compilation. Les producteurs reproduisent scènes et comparatifs avec les
politiques originales. Aucun binaire/objet livré dans l’archive ; pas de
qualification globale ou autre plateforme déduite de ce lot ciblé.
