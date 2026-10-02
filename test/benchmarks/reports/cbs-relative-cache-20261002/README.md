# Cache des conflits relatifs CBS — 2 octobre 2026

Le domaine temporel certifie déjà que retirer un départ commun conserve
l’existence d’une collision. Un cache séparé réutilise désormais cette propriété :
identités des agents et routes, signe et bloc de 64 écarts de départ. Deux masques
retiennent les écarts évalués et ceux en conflit. Les évictions rappellent l’oracle
continu existant ; elles ne constituent jamais une réponse négative implicite.

Le cache ne fournit **pas** de date de premier contact. Le domaine général conserve
son cache absolu et son contrat actuel. L’activation reste derrière la certification
existante (lattice temporelle exacte, attentes initiales séparées, fin stationnaire).
Aucune hypothèse Ground/Volume, taille de groupe ou disposition de scène n’est ajoutée.
Le contexte commun permet de remplacer uniquement le prédicat de collision.

## Validation

- 3 456 comparaisons supplémentaires aux corps balayés exhaustifs : trois échelles,
  deux ordres, décalages communs, frontières de blocs, caches de 0/1/4 096 entrées.
- 4 128 interrogations équivalentes ne demandent que 129 évaluations d’oracle ;
  chaque interrogation reste comptabilisée et les hits vérifient l’annulation.
- Identités des routes/agents vérifiées sous éviction forcée dans une seule entrée.
- 16/16 CBS/Recast ; 34/34 coordination et Java FFM/Spotless/Javadoc ; trois suites
  Studio, 76/76 arrivées ; 21/21 benchmarks historiques.
- Huit CSV Recast physiquement identiques à `48c07952` : empreintes dans l’archive.
- Clang-tidy : aucun diagnostic du projet. Audit AST : aucun nouveau groupe
  substantiel ni nouveau fichier en erreur ; 213 fichiers présentent encore des
  limites de parsing préexistantes, ce n’est pas une preuve de zéro duplication.

## Mesures

Windows ARM64 Release, budgets et seuils inchangés.

| Charge | Avant | Après |
| --- | ---: | ---: |
| Undulating 16 aller, expansions | 7 602 740 | 5 605 347 |
| Undulating 16 retour, expansions | 1 610 316 | 1 518 980 |
| Aller, pic recherche en octets | 12 740 528 | 12 969 904 |
| Retour, pic recherche en octets | 10 183 792 | 10 258 256 |
| Croisement Studio, expansions | 20 545 | 20 545 |
| Croisement, pic recherche en octets | 1 022 760 | 1 252 136 |

Le nombre de nœuds admis d’Undulating reste 1 420/67 et les routes sont identiques.
Huit alternances contrôlées du croisement : médianes 1 089,66 → 1 087,31 ms,
contrôle de référence 1 088,35 ms. Non-régression validée, **aucun gain de temps global
significatif revendiqué**. Le cache augmente la mémoire ; toutes ses allocations
passent par le même budget PMR, avec une capacité bornée par les paramètres existants.

La première variante chargeait deux fois les misses ; le garde de ressources l’a
refusée (20 806 expansions). Le hit est désormais chargé par le cache, le miss par
l’oracle inchangé. L’échec et la correction sont conservés dans l’archive.

## Blocages et suite

Les catalogues Volume 12/24 restent à **1 000 000 expansions**, 507/13 admissions.
Les 48/96 routes sont préparées, mais aucun horaire complet n’est livré. Une sonde
retirée des sources de production mesure 740 116 / 872 338 expansions dans l’oracle
sur ces deux refus. Les nœuds montrent aussi des bornes descendantes : l’estimation
locale peut perdre de la force après partition malgré la restriction du domaine.
La prochaine piste est la conservation des bornes héritées dans la recherche,
avec les mêmes oracles d’optimalité et les mêmes plafonds.

Les neuf blocages Ground et les autres limites des quatre lots restent ouverts.
Ce commit ne clôt pas PLAN-001.

Rejeu : profils `cbs-bounds`, `cbs-scale`, `coordination`, `formation-routing` de
`tools/test/development.py`. L’archive contient les sondes, rapports complets,
benchmark contrôlé et manifeste SHA-256. La [preuve visuelle conservée](../cbs-spatial-20261002/proof.png)
représente les mêmes trajectoires du croisement ; aucune nouvelle image dupliquée.
