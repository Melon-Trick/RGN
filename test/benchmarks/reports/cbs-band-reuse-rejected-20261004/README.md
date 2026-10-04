# CBS : consultation payée des bandes — essai rejeté

Essai du **4 octobre 2026**, ARCH-001 / PLAN-001, référence
`56d4d11ab93ca080bb2c5f2135a981286901cbda`. **Aucune intégration** : dix scènes fonctionnelles
conformes, mais trois pics scratch augmentent et les deux 12 consomment plus
de contrôles. Aucun 24 résolu ; seuils, quotas et workloads conservés.

## Contrats et périmètre

Le candidat consulte les bandes de retard déjà certifiées dans le même snapshot,
routes et fenêtre. Chaque entrée examinée paie un contrôle ; aucune allocation
ou géométrie nouvelle. Une bande contenant le départ relatif permet de calculer
le plus proche départ de sortie. Le kernel radial courant reste le repli sur
absence de preuve, et le cache de scalaires/minima conserve ses charges/capacité.
Contrats de consultation et de borne, calcul de sortie et politique sans bande
dans des unités distinctes. Ce prototype laisse encore dispatch et kernel
radial dans le propriétaire de mémorisation : le point A10 doit être séparé
avant une prochaine intégration, indépendamment des passes finies.

Les tests de borne portent sur les coûts d’arrivée avec un quantum positif
commun aux participants, comme le contexte natif actuel. La seule monotonie
ne suffit pas pour généraliser à des objectifs pondérés différents ; les bornes
terminales n’ont aucune sortie sûre hors fenêtre. Aucun mode public/ABI ajouté.

## Quatre catégories

1. **Oracle indépendant** : 263 160 cas, 161 928 optima finis / 101 232 noPath,
   énumération des départs des deux agents, fenêtres 0/1/3/7, minima propagés,
   bandes internes/terminales, quanta .125/.5/1, coûts de base et identités
   basses/hautes, plafonds finis/infinis. Contrat de lecture vide/payée,
   identité de route/départ et annulation. Tous les cas passent.
2. **Anciens contrats/consommateurs** : contrat complet du domaine, supports
   1 312 500, phases/contacts bit-à-bit, minima/identités/lectures historiques.
   Cinq exécutables passent : optima fixes, catalogues, catalogues larges
   (256 × 3 375 et 256 × 8 000), Engine bidirectionnel, huit catalogues physiques
   jusqu’à 128 et 72 variantes de quotas. Quota froid conservé.
3. **Studio/ressources** : dix replays ; mêmes routes/coûts/arrivées sur les
   deux 12, contrôles **719 643 → 721 055** et **168 400 → 168 477**.
   Huit 24 restent refusés au million, sans impossibilité certifiée.
   Sept gardes mémoire passent, trois échouent : retour +40 octets,
   corps aller +1 464, repère retour +5 416. Les lectures supplémentaires
   coûtent plus que le réemploi sur les 12 ; aucune vitesse mesurée ou prédite.
4. **Intégrité** : SHA main/WSL, bibliothèque et Studio vivants inchangés ;
   seul un objet d’une copie isolée contient le candidat. Gardes du dépôt
   conformes. Aucun nouveau rejeu C/Java/publication, campagne CPU ou qualification
   globale du candidat rejeté ; physique hôte `not_simulated`.

| Scène | Contrôles | Admissions | Pic scratch (octets) |
| --- | --- | --- | --- |
| catalog-12-volume-False | 719643 → 721055 | 907 → 907 | 3719168 → 3719168 |
| catalog-12-volume-True | 168400 → 168477 | 53 → 53 | 2955616 → 2955616 |
| catalog-24-volume-False | 1000000 → 1000000 | 358 → 358 | 5970168 → 5970168 |
| catalog-24-volume-True | 1000000 → 1000000 | 189 → 190 | 5649200 → 5649240 |
| catalog-24-volume-False-mixed | 1000000 → 1000000 | 548 → 549 | 6744416 → 6745880 |
| catalog-24-volume-False-order | 1000000 → 1000000 | 357 → 357 | 5954768 → 5954768 |
| catalog-24-volume-False-transform | 1000000 → 1000000 | 350 → 350 | 5850864 → 5850864 |
| catalog-24-volume-True-mixed | 1000000 → 1000000 | 425 → 424 | 6576320 → 6576320 |
| catalog-24-volume-True-order | 1000000 → 1000000 | 199 → 199 | 5690376 → 5690376 |
| catalog-24-volume-True-transform | 1000000 → 1000000 | 218 → 221 | 5714560 → 5719976 |

![Différences scratch mesurées](resource-deltas.png)

Rouge : hausse rejetée ; vert : égalité ou baisse, axe commun. Les pics/counters
sont ceux des sorties natives. [Diagnostic préalable](../cbs-band-reuse-profile-20261004/README.md)
distinct d’une économie prédite ; le candidat montre pourquoi la couverture
d’une preuve ne suffit pas. L’[essai de scalaire](../cbs-cached-support-rejected-20261004/README.md)
reste aussi rejeté.

Prochaine action : séparer sous contrats composition du coût à routes fixes
et noyau radial, mémorisation seule dans le propriétaire du cache ; préserver
exactement priorités/contrôles/ressources et rejouer les consommateurs avant
toute optimisation. PLAN-001/ARCH-001 restent ouverts ; aucun ticket clos.

## Preuves et rejeu

Linux x86_64, Clang 22.1.8 Release/libstdc++13, CMake 3.28.3/Ninja 1.11.1,
JDK 25, CPU ; Vulkan/LAB/profiling désactivés. Checkout WSL
`c738208ce6e18a2b83eb3d1b52e892d73479ad5f`, sources synchronisées.
Rapports sous Linux `/tmp`. [evidence.zip](evidence.zip) :
**94 entrées**, **1148244 octets**,
SHA-256 `ff818fae56c79f0c98c1a56fb58fdd5c8328cd285e4f12fe0d72a39027d930b4`, relecture ZIP conforme.
[Manifest](manifest.json), [mesures](measurements.json), [gardes](guards.json).
Extraire, adapter les chemins des producteurs puis reconstruire le candidat,
lancer contrats, consommateurs et replays. Les sources, commandes, configurations,
scènes, sorties et politiques sont conservées, sans binaires livrés.
La production conserve le lot [supports](../cbs-route-support-20261004/README.md).
