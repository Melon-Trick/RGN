# CBS : décomposition en groupes, essais refusés

PLAN-001 / ARCH-001, 10 octobre 2026. **Aucun des huit grands exacts résolu ;
aucun prototype intégré.** Production `fbf12659`, ABI1.124, quotas inchangés.
Deux campagnes complètes et sept probes supplémentaires produisent 23 rapports.
Tous refusent au million, zéro arrivée. Les corps restent à l’arrêt : les audits
de sécurité du refus ne constituent pas une exécution physique réussie.

## Cinq catégories de preuves

1. **Optimum fini indépendant.** 3 072 problèmes : 2/3/4/5 acteurs,
   2/3 options, 64 graines, trois échelles et deux ordres. L’assemblage est
   comparé à toutes les affectations globales, sans réutiliser les partitions.
   Premier choix de fusion : 3 342 alternatives / 2 568 fusions. Choix équilibré
   et minima conservés : 3 846 / 2 739. Le solver de groupe du modèle énumère
   ses propres affectations ; cette preuve ne qualifie pas la projection physique
   ni les admissions du moteur CBS natif.
2. **Départs plafonnés.** 37 440 fenêtres sur une grille entière dyadique,
   7 168 recherches contre énumération complète, puis 36 864 anciens départs
   avec capacités, ordre, exclusions et contrôles. Huit refus numériques,
   deux fenêtres trop larges et trois préfixes d’annulation sont conservés.
   Le plafond individuel retire les minima des autres acteurs du plafond du
   groupe ; il ne retire aucun départ pouvant respecter ce coût. Un refus
   dans cette restriction ne prouve jamais l’impossibilité sans plafond.
3. **Substitution et ownership.** Préférence Open évaluée une fois à l’entrée,
   jamais dans le comparateur : 128 substitutions / 16 384 combinaisons et
   propriété PMR. Adaptation des participants : 1 536 comparaisons indépendantes,
   priorité du diagnostic des tiers et deux refus propagés. Contrôleur de
   groupes : 515 préfixes d’interruption et 52 allocations refusées, zéro
   PMR vivant après retour. Ces quatre fixtures passent GCC13 et Clang22
   ASan/UBSan. Cache de paires mappé : 384 contrôles / 320 lectures payées,
   identités originales, NoPath, métadonnées locales et restriction séparée,
   GCC13 seulement. Pas de revue stricte/complexité complète ni de mutants
   compilés de ce nouveau périmètre.
4. **Studio réel sous caps initiaux.** Premier conflit puis fusion équilibrée
   rejouent chacun les huit scènes exactes, configuration consommée identique,
   1 000 000 contrôles / 4 096 admissions / 64 MiB, 1 800 pas, timeout120 s.
   Sept autres variantes testent seulement l’aller standard ; elles ne donnent
   aucun verdict sur les sept autres scènes. Les sources réutilisent le moteur,
   les domaines, les objectifs, les oracles et la comptabilité existants.
5. **Anciens consommateurs et refus réel.** Trois exécutables historiques
   relinkés sur l’essai avec préparation globale : réservations et composition
   passent, catalogue refuse sur le quota d’un nœud. Le message exact est
   `infeasible catalog branches consumed the original node quota` : plusieurs
   racines de groupes remplacent à tort l’unique admission canonique. Ce refus
   interdit l’intégration, indépendamment des preuves abstraites. Aucun nouveau
   scope Java/Recast/desktop, campagne temporelle ou qualification globale.

## Mesures de l’aller standard

Toutes les lignes ci-dessous refusent à 1 000 000 contrôles, zéro arrivée.
Davantage de nœuds admis ne démontre ni progrès vers une solution ni gain CPU.

| Composition privée | Admissions | Pic PMR (octets) |
| --- | ---: | ---: |
| Référence incrémentale acceptée | 603 | 5 379 844 |
| Premier conflit | 276 | 4 975 648 |
| Fusions équilibrées et minima | 222 | 4 945 432 |
| Fenêtres de coût | 487 | 4 976 224 |
| Cache physique partagé, préférence après coût | 684 | 5 000 560 |
| Préférence avant coût, borne exacte première | 686 | 5 001 972 |
| Départs avec participants partagés | 843 | 5 056 516 |
| Domaine d’options existant | 1 940 | 4 974 748 |
| Masques de racine globale | 834 | 5 052 236 |
| Minima de paires partagés sans plafond | 898 | 5 106 800 |

Les groupes équilibrés atteignent initialement six membres ; fenêtres et caches
permettent d’atteindre une fusion à douze membres, sans la terminer au quota.
La préparation globale conserve 92 routes sur96 et ne débloque pas ce cas.
Les minima partagés empruntent uniquement le même snapshot sans plafond ni
occupation de groupe externe ; les recherches restreintes possèdent leur pool.
Les historiques de graphe restent locaux, même lorsque les certificats physiques
sont partagés. Aucune exception de scène ou augmentation de quota.

![Les huit refus des groupes équilibrés](work.png)

Rouge : refus ; même échelle et caps. Référence : sorties datées de l’archive
privée du [correctif accepté](../cbs-incremental-constraint-20261010/README.md),
réutilisées ici ; aucune nouvelle exécution de la référence revendiquée.

## Décision et suite

La [référence Independence Detection, raffinements1–2](https://trevorstandley.com/papers/ID_for_MAPP.pdf)
combine alternatives de coût égal et réduction des conflits avec les autres
groupes. Son modèle sur grille ne remplace pas les corps, catalogues et fenêtres
physiques RGN. La préférence secondaire garde la borne exacte première ; elle
ne certifie pas le minimum du nombre de conflits extérieurs.

La prochaine composition doit partir de la racine préparée **et admise** par
le moteur commun, préserver son retour immédiat et ses quotas historiques,
reprendre les optima unaires déjà certifiés sans créer des racines singleton,
et emprunter les certificats de paires avec leurs identités et restrictions.
Un port de continuation explicite doit conserver la boucle CBS unique. Ensuite :
oracle indépendant, contre-exemple du quota rouge/vert et tests physiques avant
les huit cas. Aucun de ces acquis futurs n’est annoncé comme réalisé.

Contrats et composition existent dans les sources privées, mais responsabilité,
imports, complexité, substitutions physiques, interruptions et parité restent
à revoir avant intégration. ARCH-001 / PLAN-001 gardent également le diagnostic
préexistant `constrainedPairBounds` à22. Rien n’est ajouté aux sources de
production, aucun ticket clos et aucun progrès universel ou mémoire processus
qualifié. Les essais sont des preuves archivées, pas des modes disponibles.

[Mesures](measurements.json), [référence datée](reference.json),
[isolation des neuf archives](archive-isolation.json),
[provenance et limites](receipt.json), [SHA de chaque entrée](manifest.json),
[sorties/refus](evidence.zip), [producteurs et overlays](producers.zip).
