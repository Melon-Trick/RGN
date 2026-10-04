# CBS : fenêtres communes et cache compact

PLAN-001 / ARCH-001, **4 octobre 2026**, référence `aeea8411`.
Les plages d’index sont réduites aux enfants existants qui couvrent leur fenêtre
temporelle commune, sans changer points, géométrie, holds ou identités. Chaque
descente est admise avant mutation locale ; toute paire réduite repasse dans
le kernel exact **avec sa propre charge**. Pas de crédit, sondage caché ni pool
ajouté. Les policies plage entière/fenêtre commune sont dans leurs unités,
contrats de ports/réduction et composition canonique distincts, choix de split
par nombre de segments et oracle continu communs. Endpoints/contrôles empruntés
synchrone, valeurs retournées ; aucun callback retenu ni nouveau mode public/ABI.

L’essai aux 4 096 slots échoue sur **huit pics scratch** : l’exploration progresse
mais retient davantage d’états. Le cache privé est limité à **2 048 slots de
64 octets**, une allocation PMR, identités et complétudes inchangées ; aucune
limite publique de nœuds/travail/octets modifiée. Moins de slots peut provoquer
des recalculs : ce compromis est vérifié sur les scopes ci-dessous, sans promesse
universelle. Les gardes initiaux sont conservés, les huit refus archivés.

## Cinq catégories

1. **Contrats et régressions** : 66 000 domaines de plages (deux policies),
   chaque feuille temporellement pertinente couverte indépendamment, tailles
   non puissances de deux, échelles/temps translatés/holds. Quotas de descente
   0/1/3, **28 320 refus**, inputs immuables, waits sans descente/callback.
   Deux corpus non uniformes de **5 184 cas** chacun : deux policies, oracle
   quadratique, mêmes premiers contacts ; 3 072 visites en baisse/522 en hausse
   dans le corpus prototype, sans prédiction de gain global. **60 cas mémoire**,
   quotas de nœuds 0/1/7/2 048/4 096/65 536, refus allocation/annulation,
   pool immuable/libéré : test retenu rouge avec l’ancienne capacité, vert après.
   Tous les anciens supports, bits/collisions/complet/partiel et minima du
   contrat de domaine sont rejoués.
2. **Anciens lots et parité** : CBS **11/11**, Recast/mondes édités/catalogues
   **18/18**, coordination C++/C/Java **35/35**, Java FFM/Javadoc/publication.
   Cinq consommateurs historiques, optima fixes/catalogues/larges, Engine et
   huit catalogues physiques passent ; **72 quotas physiques** conservés.
   Les deux sens au quota froid original **251** passent, 246 → **242** contrôles.
   Le 400/400 Linux historique n’est pas présenté comme qualification actuelle.
3. **Studio/ressources** : dix replays finaux exactement égaux aux prototypes,
   routes/coûts/arrivées/sécurité des 12 inchangés. Contrôles **718 765 → 704 224**
   et **169 027 → 163 975**, **−2,02 %/−2,99 %** ; scratch −131 072 octets chacun.
   Dix gardes mémoire passent et dix pics baissent. Les huit 24 restent refusés
   au million et zéro arrivée : originaux **354/187 → 371/198** admissions,
   scratch **−100 744/−94 112 octets**, sans preuve d’impossibilité ni de progrès
   universel. PLAN-001 n’est pas conclu par ce lot.
4. **Performance contrôlée** : **21 contrats + 21 comparatifs** historiques et
   huit catalogues physiques, même objet de test, huit tours et contrôle de
   référence stable. Native 2/16/64/128 agents, deux sens : contrôles
   246/3 585/100 822/742 276 → **242/3 553/100 694/742 020**, scratch −131 072
   octets sur chaque cas, mêmes routes/coûts/statuts/publication. Médianes
   **385.83 → 385.46 ms**,
   aucun gain CPU revendiqué ; seuils et workloads inchangés.
5. **Architecture/intégrité** : contrats consommés, policies et composition
   séparées, kernel commun ; comparaison index **12**, réduction **5**,
   moteurs/budgets/objectifs partagés. Une seule unité de production utilise
   l’index (CBS), consommateurs natifs découverts/revus ; trois unités au lint
   strict. Bibliothèque finale SHA identique au prototype, au Studio final et
   aux deux campagnes temporelles : pas de seconde campagne inchangée.
   Sources main/WSL/hashes et gardes Java/RGN/IDE/diff vérifiés ; fixtures propres.
   Coûts/radial/cache 4/14/4, moteur 22, scheduler 11 conservés ; kernel départ
   38 et audit transversal restent ARCH-001/PLAN-001, sans conformité globale.

| Scène | Contrôles | Admissions | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 718765 → 704224 | 907 → 907 | 3719168 → 3588096 |
| catalog-12-volume-True | 169027 → 163975 | 53 → 53 | 2955616 → 2824544 |
| catalog-24-volume-False | 1000000 → 1000000 | 354 → 371 | 5962496 → 5861752 |
| catalog-24-volume-True | 1000000 → 1000000 | 187 → 198 | 5643024 → 5548912 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 546 → 558 | 6744328 → 6630896 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 355 → 369 | 5941136 → 5832064 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 350 → 361 | 5847752 → 5741000 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 424 → 435 | 6576320 → 6469024 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 201 → 214 | 5687216 → 5590264 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 216 → 234 | 5702976 → 5617432 |

![Variations scratch mesurées](resource-deltas.png)

Vert : baisse mesurée, même axe/scènes/quotas. Les refus immobiles des 24 ne
qualifient pas leur progression ; physique hôte not_simulated. Fenêtres finies,
forecasts chronologiques admis et limites corporelles/host existantes restent
nécessaires. Pas de qualification globale, autre plateforme ou GPU.
Prochaine action : réattribuer le travail après réduction/compaction sur les
originaux et six variantes avant prochain kernel. Les 30,14 %/47,40 % de
comparaison d’index au [profil précédent](../cbs-current-work-profile-20261004/README.md)
précèdent ce lot, et ne sont pas des mesures du code courant.

Linux x86_64 Clang22.1.8 Release/libstdc++13, CMake3.28.3/Ninja1.11.1, JDK25 ;
CPU, Studio/Ground/avoidance/Jolt actifs, Vulkan/LAB/profiling désactivés. WSL
c738208ce6e18a2b83eb3d1b52e892d73479ad5f, sources synchronisées ; rapports
Linux puis copie terminée. [evidence.zip](evidence.zip) : **942 entrées**,
**3762429 octets**, SHA-256 `2c9aac7a1335a10ebe0930c74961df6902bc18f5ecfe4cad20be986522842674` ; ZIP relu.
[Manifest](manifest.json), [mesures](summary.json), [gardes](guards.json).
Producteurs/sources/scènes/logs/politiques/configuration retenus, pas de binaires.
Rejouer sur aeea8411, appliquer integrated/, adapter les chemins, réutiliser les
scopes et comparatifs documentés. Gradle réutilise nativeTest.
