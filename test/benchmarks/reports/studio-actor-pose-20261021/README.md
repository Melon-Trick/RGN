# Certifier la pose réellement publiée dans Studio

Correctif ciblé du **21 octobre 2026**, référence `6c30e644`.
La sélection de la position/vitesse appartient maintenant au même contrat pur
`selectActorPose` pour le contrôle du support et la publication. Elle conserve
la priorité du modèle, de l'état d'action complet, de la position d'action,
puis de l'observation physique ordinaire ou de la vitesse à intégrer.
Une réservation utilise sa commande et ignore l'état du solveur réciproque.

Le test rouge reproduit un état d'action complet en position 3 alors que la
position d'action vaut 1 : le contrôle certifiait 1, la publication appliquait 3.
Les nouvelles variantes vérifient aussi qu'une pose du solveur située dans le
support ne peut autoriser une commande réservée qui en sort. L'observation de
vitesse absente refuse désormais avant de modifier la pose, sans déréférencement
d'un `optional` vide.

## Cinq catégories

| Catégorie | Preuve retenue |
| --- | --- |
| Régression et substitutions | Rouge/vert ; douze variantes, trois échelles et quatre orientations/translations. Sources de pose différentes, modèle prioritaire, état d'action complet, rail délégué, observation physique et intégration ordinaire/réservée. |
| Géométrie et refus | Support convexe retenu ; déplacements réservés et états complets hors support refusés même si le solveur propose une pose admissible. Absence de vitesse, refus de synchronisation et publication des métadonnées restent caractérisés. |
| Consommateurs historiques | 17 contrats Windows et 17 Linux : réservations, reprises, CBS exact/borné, actions, modèles composés, guidance stationnaire, intentions et arrêt, frontières et baseline164 ; corpus Recast externe natif et corpus réservé Studio. Desktop Windows et rapporteur Linux compilés. Aucun passage global Studio/GUI revendiqué. |
| Architecture et mémoire | Un contrat de valeur commun ; aucun nouveau mode, algorithme, réglage ou ABI. Trois unités passent Clang et la revue stricte ; sanitaires partiels et Memcheck du consommateur complet. La sélection coûte O(1) en temps et mémoire auxiliaire, sans allocation ni callback ; les autres coûts sont séparés dans le commentaire d'implémentation. |
| Identité et observation | SDK natifs Windows/Linux identiques au lot précédent ; bindings et sources protégées inchangés. Les preuves datées des 21 binaires natifs sont héritées par identité, sans nouvelle mesure CPU. Rendus issus des traces Studio réelles, dans les deux sens. |

Les sources, recettes, JUnit, sorties et rapports natifs sont figés dans
[`evidence.zip`](evidence.zip) et indexés dans
[`qualification.json`](qualification.json). `verify.py --current` ajoute la
comparaison des sources courantes ; il ne relance pas les tests.
Les sanitaires instrumentent seulement les unités Studio modifiées et leur
consommateur, avec les dépendances natives inchangées non instrumentées.

## Traces Studio

Le rendu de gauche correspond à l'aller, celui de droite au retour du croisement
réservé à deux acteurs. Orange : trace exécutée ; bleu : route calculée ; turquoise :
corridor ; gris : terrain. Configuration Windows GCC13 Release, pas natif du
rapport ; les bornes spatiales sont les mêmes dans les deux sens.
Les rapports conservent leur verdict global `unverified` : les arrivées et les
contrôles corporels échantillonnés ne constituent pas une qualification globale
de physique ou de contact. Aucun gain d'arrivée ou de performance n'est annoncé.

![Trajets réellement publiés dans Studio](studio-replays.png)

```powershell
python tools/test/development.py --scope editor-motion --build build/Windows/editor
python test/benchmarks/reports/studio-actor-pose-20261021/verify.py
```

La campagne étendue exacte et sa sélection de 17 contrats figurent dans les
recettes figées. Le [propriétaire natif de continuation](../movement-continuation-20261021/README.md)
reste livré séparément ; ce correctif n'intègre pas son dispatch dans Runner,
ne choisit aucun ordre/dépendance et n'autorise aucune reprise implicite.
La publication collective Studio reste la prochaine action PLAN-001.
Le plafond historique de 10 000 points de trace dans la publication reste
inchangé ; son exposition/admission relève encore d'ARCH-001/PUB-001. La revue
ciblée ne constitue pas une conformité globale aux règles de configuration.
Les neuf grands refus Ground restent ouverts ; `remaining` reste à 108/212,
avec 11 tickets actifs. Aucune case n'est close par ce lot.
