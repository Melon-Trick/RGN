# PLAN-001 — fusion exacte des paires MAPF, 23 septembre 2026

Le dernier plafond CBS du corpus Recast est résolu : **38/40 horaires** réussissent,
contre 37/40 sur `a5bdd41c`. Correctif : `715282e9`. Les deux `NO_PATH` après édition d'undulating restent
inchangés dans l'horizon configuré. Aucun ancien succès ne régresse, aucun coût
somme des arrivées n'augmente. Les plafonds restent à **512 nœuds high-level** et
**32 ticks de 0,25 s** ; aucun quota n'est relevé.

| Corpus | Succès avant → après | Expansions avant → après | Conflits CBS avant → après |
| --- | --- | --- | --- |
| dungeon | 19/20 → 20/20 | 62 884 → 30 750 | 518 → 106 |
| undulating | 18/20 → 18/20 | 50 519 → 17 065 | 714 → 76 |

Le total des expansions diminue, mais neuf anciens succès explorent davantage
d’états après fusion (voir le détail dans `comparison.json`). Le seuil interne
n’est donc pas une garantie de gain pour chaque requête.

Le cas dungeon original 11 passait auparavant par 512 nœuds/23 865 expansions sans
publier d'horaire. Il termine avec 16 nœuds/4 150 expansions, arrivées à 0,75 s et
6,25 s (somme 7 s). `baseline-red.log` reproduit le refus avec le solveur de main et
le même nouveau test. `comparison.json` conserve aussi les 40 cas du lot précédent.
Les CSV compressés proviennent des sorties natives, avant/après édition et dans
les deux directions d'échange. Le temps de calcul affiché est la mesure de ce
replay, pas une comparaison statistique de vitesse.

![Horaire natif du dernier échange difficile](dungeon-case11.png)

## Algorithme et budgets

Un job de deux agents qui traite huit conflits fusionne les recherches et repart
en A* joint exact, suivant l'idée de [MA-CBS](https://ojs.aaai.org/index.php/SOCS/article/view/18244).
Les mouvements en cours restent dans l'état ; les décisions surviennent à leurs
extrémités, avec durées/vitesses distinctes. Des distances inverses exactes servent
de bornes admissibles. Choisir l'arrivée finale réserve le but jusqu'à l'horizon ;
le traverser puis le quitter reste possible. Collision continue et construction
bornée des plans réutilisent les mêmes fonctions que CBS.

La fusion consomme un nœud high-level ; les expansions avant/après redémarrage et
la préparation des bornes sont cumulées. Les états joints respectent le quota
low-level. Une impasse ou un quota dépassé publie zéro route. Aucun nouveau mode
public ni modification ABI : les builders C++/Java et les structures C existants
configurent les mêmes limites. La fusion de sous-groupes dans un job plus grand
n'est pas livrée.

## Contrôles

- 5 193 comparaisons de coût à un oracle indépendant : tous les couples de départs
  et buts distincts de la grille 3×3 (5 184), plus neuf cas à trois agents.
- Anneau à vitesses différentes dans les deux directions, impasse sans horaire,
  quotas d'expansions et d'états atteints **après** fusion, collisions continues,
  vitesses, buts tenus, annulation et identités de portails.
- Quatre tests MAPF C++/C/corpus en profil complet et minimal ; suite Java 25 complète,
  avec anneau hétérogène et refus borné passant par l'ABI C.
- clang-tidy du solveur et des tests ; audit de méthodes : 1 332 fichiers,
  7 858 méthodes, aucun clone exact substantiel dans les fichiers modifiés.
  Les 152 fichiers avec erreurs de parse globales restent signalés, aucun dans le lot.
  jscpd refuse toujours son seuil global zéro sur les mêmes trois blocs d'imports
  Java (0,04 %) ; aucun nouveau clone, aucune suppression du seuil.

La campagne `native-common.json` est acceptée : **144/144** tests référence,
**171/171** candidat, **21/21** contrats et comparatifs de benchmarks. La référence
générale est `441c3faa` ; la reproduction ciblée du plafond utilise `a5bdd41c`.
`regression.json` conserve les seuils, échantillons alternés, contrôles référence,
métriques et empreintes des binaires ; les journaux/JUnit sont compressés dans
`regression-logs.zip`. Aucune campagne n'a été relancée jusqu'au vert.

SpotlessCheck et clang-format passent. Après la campagne, les dernières corrections
de format ne changent aucun token hors commentaires (`format-equivalence.json`) ;
les quatre tests MAPF passent à nouveau après recompilation. `sources.json`
identifie les fichiers finaux. La validation de ce lot est Windows ARM64 Release ;
Linux/macOS n'ont pas été rejoués ici.

## Limites restantes

Les 16 refus de recherche sous congestion restent ouverts. L'exécution fine,
les capacités par agent, les réservations exécutées, les formations et les
consommateurs Engine/Studio ne sont pas livrés par ce correctif. Le GPU reste à
profiler puis développer. PLAN-001 et ARCH-001 restent partiels.
