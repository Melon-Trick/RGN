# CBS : adresse de minimum fondée sur le masque complet

Lot du **4 octobre 2026**, PLAN-001 / ARCH-001, référence `625da78a`.
La sélection d’adresse agrégée dépend désormais des six mots de son identité
complète, avec le kernel de hash partagé du framework. Le premier scalaire
reste transporté par la même lecture payée : aucun second sondage, crédit,
pool ni géométrie ajouté. Identités exactes et complétudes restent vérifiées
dans le stockage, même quand deux hashes se heurtent. La politique ancienne
et la nouvelle sont dans leurs propres unités sous `CbsPairSlotSelection` ;
la composition statique sélectionne la nouvelle, le minimum fini est partagé.
Il s’agit d’un choix de stockage privé, pas d’un nouveau mode ABI/public.

Le [diagnostic](../cbs-pair-slot-profile-20261004/README.md) a mesuré 70/44 misses
après minima complets publiés sur les originaux 24. Des masques au même premier
scalaire partageaient l’adresse ; chaque miss n’est pas attribué à cette cause.
Une adresse différente peut perdre le scalaire normalement disponible : le
compromis est mesuré, sans gain CPU Studio revendiqué.

## Cinq catégories

1. **Contrat commun et régression** : 2 560 cas indépendants par politique,
   5 120 total, quatre capacités 1/7/16/4 096, ordres, routes basses/hautes,
   masques singleton/ambigus, fenêtres/minima, valeurs/noPath et optima par
   énumération. Une seule lecture primée, hits complets avec un contrôle.
   Régression des deux masques au même premier scalaire : ancienne politique
   rouge, nouvelle verte, quatre variantes retenues dans le contrat courant.
2. **Anciens lots et parité** : CBS 11/11, Recast/catalogues 18/18,
   coordination 35/35, suite Java FFM/Javadoc/publication ; 72 quotas physiques
   et les deux sens au quota froid original 251 passent (246 contrôles).
   Cinq anciens consommateurs passent aussi : optima fixes/catalogues larges,
   Engine et huit catalogues physiques. Aucun seuil ni workload relâché.
3. **Studio/ressources** : dix scènes finales, quatre originaux et six variantes
   corps/ordre/rotation-translation. Routes/coûts/arrivées/sécurité exacts sur
   les 12 ; aller **719 643 → 718 765** contrôles, retour **168 400 → 169 027**,
   soit −878/+627. Le retour consomme 0,37 % de contrôles supplémentaires.
   Dix gardes mémoire passent ; sept pics des 24 baissent, trois pics égaux.
   Huit 24 restent refusés au million, originaux 358/189 → 354/187 admissions,
   sans preuve d’impossibilité. Ce lot ne conclut pas PLAN-001.
4. **Performance contrôlée** : 21 contrats et 21 comparatifs historiques passent,
   ainsi que huit catalogues physiques au même objet de test, métriques exactes
   et contrôle stable sur huit tours. Médianes 385.54 →
   385.58 ms. Aucun gain CPU revendiqué.
5. **Architecture/intégrité** : contrat de sélection pur, politiques séparées,
   composition et kernel commun, trois consommateurs au lint strict. Même
   bibliothèque finale dans Studio et les deux campagnes temporelles ; sources
   main/WSL/SHA vérifiées. Quatre cas de régression ajoutés après le replay
   n’altèrent aucune source de production : CBS 11/11 et lint du consommateur
   fraîchement rejoués. Complexité sélection complète 1, composition 8 ;
   moteurs/budgets/objectifs/collision partagés. ARCH-001 reste ouvert.

| Scène | Contrôles | Admissions | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 719643 → 718765 | 907 → 907 | 3719168 → 3719168 |
| catalog-12-volume-True | 168400 → 169027 | 53 → 53 | 2955616 → 2955616 |
| catalog-24-volume-False | 1000000 → 1000000 | 358 → 354 | 5970168 → 5962496 |
| catalog-24-volume-True | 1000000 → 1000000 | 189 → 187 | 5649200 → 5643024 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 548 → 546 | 6744416 → 6744328 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 357 → 355 | 5954768 → 5941136 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 350 → 350 | 5850864 → 5847752 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 425 → 424 | 6576320 → 6576320 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 199 → 201 | 5690376 → 5687216 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 218 → 216 | 5714560 → 5702976 |

![Variations scratch mesurées](resource-deltas.png)

Vert : baisse ou égalité ; axe commun, métriques natives des mêmes scènes/quotas.
Les hashes ne prouvent ni identité ni faisabilité, collisions vérifiées et
budgets fixes. Les objectifs restent les arrivées physiques, pas l’horizon.
Pas de qualification globale, autre plateforme, CPU Studio ou physique hôte
(`not_simulated`). La préparation des routes et les slots 64 octets sont conservés.

Prochaine action : rafraîchir l’attribution exacte du travail courant sur les
originaux 24 et variantes, avant la prochaine modification de géométrie ou de
borne. Les essais rejetés de scalaire/bandes restent dans leurs rapports.

## Preuves et rejeu

Linux x86_64, Clang 22.1.8 Release/libstdc++13, CMake 3.28.3/Ninja 1.11.1,
JDK 25 ; CPU, Studio/Ground/avoidance/Jolt actifs, Vulkan/LAB/profiling désactivés.
WSL `c738208ce6e18a2b83eb3d1b52e892d73479ad5f`, sources synchronisées.
Rapports Linux `/tmp`, archivés après clôture. [evidence.zip](evidence.zip) :
**862 entrées**, **2628451 octets**, SHA-256
`02c73560583ff4554c4bfde021de97439aad4fb7c74b8478b8be4fd468f4c2b6` ; ZIP relu. [Manifest](manifest.json), [mesures](summary.json),
[gardes](guards.json). Producteurs, sources, scènes, sorties, commandes,
politiques et configuration retenus ; pas de binaires/objets livrés.
Extraire, adapter les chemins ; sur `625da78a`, appliquer `integrated/`,
réutiliser le build et lancer les trois scopes de développement, puis les
comparatifs avec les baselines inchangées. Gradle réutilise `nativeTest`.
Les fenêtres finies/capacités relatives existantes restent nécessaires.
