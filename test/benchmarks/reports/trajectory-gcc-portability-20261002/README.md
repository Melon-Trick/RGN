# Points de bord et GCC 13 — 2 octobre 2026

GCC 13 Release `-Werror -Wnull-dereference` refuse la relocation inlinée de
`vector::insert` dans `addBoundaryRuns`, malgré son contrat d’entrée non vide.
Réserver la capacité au préalable laisse le refus intact ; cet essai est conservé.

Les mêmes points interpolés sont désormais ajoutés à la fin du buffer propriétaire,
puis déplacés à leur position par les permutations standard. Les guards, ordre,
positions, modes, budgets et oracles restent identiques. La fonction demeure un
helper privé du fitter ; aucun dispatch ni nouvelle stratégie créé.

[Preuves](evidence.zip) : module mouvement GCC 13 strict compilé après le correctif.
Le scope GCC inclut le contrôle shader de source, distinct de la compilation ;
il ne prétend pas exercer les binaires de navigation GCC.
Clang 22 Release : **7/7** contrats trajectoire, Ground, Volume, contrôleur,
visibilité, actions et layout Java passent, puis toute la suite Java native et
la publication locale via Gradle. Les contrats Ground comprennent les limites
convexes, les routes inversées, miroirs et translations.
[Les sept sorties de contrat](contract-output-equivalence.json) sont identiques
à celles de la campagne native précédente, y compris leurs métriques mesurées.

Ce correctif de portabilité ne change pas les primitives de courbe et n’annonce
aucun gain de performance. La campagne complète native, les corpus Studio refusés,
la qualification GCC complète et les autres plateformes restent distincts.
