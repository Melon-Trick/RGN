# Algorithmes de lissage

Le choix est une composition **optimisation des points → courbe → certification**.
Le suivi de vitesse intervient ensuite. Les actions (saut, échelle, téléportation
hôte…) gardent leurs endpoints et ne sont jamais fondues dans une spline.

## Courbes et optimiseurs disponibles

| Courbe | Construction | Limites |
| --- | --- | --- |
| Polyligne | Segments droits | Les angles restent des angles. |
| Hermite cubique | Tangentes partagées, bornées par les cordes voisines | Interpolation historique conservée sans optimiseur. |
| Catmull–Rom centripète | Intervalles proportionnels à la racine de la longueur des cordes | Les tangentes sont converties dans le paramètre local de chaque segment ; continuité de direction malgré les intervalles différents. |
| Spline cubique naturelle | Résolution tridiagonale en O(n), secondes dérivées nulles aux endpoints | Paramétrage par longueur des cordes. Limiteur de tangentes, tension différente de 1, portions droites aux bords et réparations de collision peuvent abaisser C2 à une continuité de direction. |

Chaque courbe accepte `NONE`, `COORDINATE_SEARCH` ou `GRADIENT_DESCENT` :

- La recherche directionnelle compare un ensemble borné de déplacements locaux.
- La descente de gradient estime les dérivées par différences centrales, projette
  le déplacement sur l'enveloppe autorisée et réduit son pas jusqu'à trouver une
  amélioration admissible. C'est une descente locale par blocs, **pas CHOMP**.
- Les deux minimisent longueur, énergie des virages et déficit de dégagement.
  L'optimisation reste optionnelle ; elle n'autorise jamais une collision.

Les interpolateurs Catmull–Rom et naturel, ainsi que les pipelines optimisés,
compactent les subdivisions collinéaires uniquement quand la corde de remplacement
passe l'oracle. Cela évite qu'une densification du chemin bloque la courbe près
d'un coin. Hermite sans optimiseur conserve son comportement historique : changer
sa géométrie implicitement peut rendre une ancienne exécution cinématique infaisable.

Le fitter compare la candidate optimisée à une référence sans optimisation,
avec un objectif mesuré sur les courbes, incluant les pics aux nœuds adaptatifs
pour éviter de manquer un virage très court. Les réparations de coin essaient
au plus huit amplitudes décroissantes lorsque la première sort du corridor.
Pour les nouveaux interpolateurs et les pipelines optimisés, leur déplacement
est également borné par `maximumKnotOffset` ; Hermite seul conserve sa réparation
historique bornée par la plus courte corde. Il garde la référence si la candidate
échoue ou n'améliore pas cet objectif. Cela ne garantit pas un optimum global,
ni un meilleur temps sur toute carte. Le coût du gradient inclut les appels à
l'oracle de dégagement : augmenter ses itérations n'est pas gratuit.

Les tangentes Hermite/Catmull et la résolution naturelle coûtent O(n). Les
optimiseurs ont un nombre borné de passes et de propositions par point ; le coût
des oracles dépend du monde. Le post-traitement discret historique de `Path`
utilise déjà un Catmull–Rom uniforme lorsque `smoothingSubdivisions` est activé.
Il produit une polyligne contrôlée par le coût de recherche ; il est distinct du
fitter de trajectoire centripète et de sa certification continue.

## Configuration commune

```cpp
engine.agent([](auto& agent) {
    agent.smoothing([](auto& s) {
        s.curve(SmoothingCurve::centripetalCatmullRom)
         .optimizer(SmoothingOptimizer::gradientDescent)
         .maximumKnotOffset(1.5F).preferredClearance(.5F)
         .curvatureWeight(8).clearanceWeight(2).iterations(8);
    });
});
```

```java
engine.agent(agent -> agent.smoothing(s -> s
    .curve(SmoothingCurve.CENTRIPETAL_CATMULL_ROM)
    .optimizer(SmoothingOptimizer.GRADIENT_DESCENT)
    .maximumKnotOffset(1.5F).preferredClearance(.5F)
    .curvatureWeight(8).clearanceWeight(2).iterations(8)));
```

Les imports viennent respectivement de `motion/trajectory/smoothing_settings.h`
et du package Java `navigation.trajectory`. `SmoothingConfig.withCurve` et
`withOptimizer` permettent aussi de composer une configuration immuable.
Le C utilise les 12 identifiants `RGN_SMOOTHING_*` dans `RgnSmoothingSettings.mode`.
L'ABI **1.70** conserve les structures, les offsets et les 401 fonctions de 1.69.
Les nombres 0/1/2 des anciennes scènes restent valides. Les noms historiques
`rounded` / `comfort` sont des alias de compatibilité, absents des menus nouveaux.
En Java, utiliser les nouveaux noms pour `switch` ou `valueOf` ; les anciens
noms sont des champs alias, pas des constantes supplémentaires dans `values()`.

L'éditeur affiche **Courbe** et **Optimiseur** dans la popup de l'agent. Le même
mode numérique est sauvegardé et repris par le runner headless ; par exemple
`modules/rgn-studio/headless.py --all --smoothing gradient-catmull-rom`.
Une stratégie hôte remplace l'optimiseur, puis conserve le fitter et l'oracle
communs : voir [contrat des stratégies](smoothing_strategies.md).

## Pourquoi ne pas ajouter tous les noms de la littérature au menu ?

Les familles utiles ont des objectifs différents :

| Famille étudiée | Usage et décision |
| --- | --- |
| Hermite / Bézier | Deux représentations du même polynôme cubique ; la certification utilise déjà son enveloppe de Bézier. Ajouter un nom seul ne crée pas un nouvel algorithme. |
| Catmull–Rom | Centripète implémenté ; les garanties théoriques de cette paramétrisation ne s'étendent pas automatiquement aux réparations/tensions. [Article des auteurs](https://www.cemyuksel.com/research/catmullrom_param/catmullrom_cad.pdf). |
| B-splines / subdivision (dont Chaikin) | Approximation avec davantage de points et gestion spécifique des endpoints ; pas intégrée dans ce lot. [Implémentation OMPL](https://ompl.kavrakilab.org/classompl_1_1geometric_1_1PathSimplifier.html). |
| Bandes élastiques, CHOMP, TrajOpt, optimisation quadratique | Optimisation de trajectoire avec contraintes et métriques distinctes. Notre gradient local ne prétend pas les implémenter. [CHOMP](https://publications.ri.cmu.edu/chomp-covariant-hamiltonian-optimization-for-motion-planning), [OSQP](https://osqp.org/docs/). |
| Clothoïdes / Dubins / Reeds–Shepp | Pertinents pour des contraintes de véhicule et de courbure ; ne constituent pas un remplacement générique des trajectoires 3D. [Travaux sur la continuité de courbure](https://arxiv.org/abs/2309.07565). |
| TOPPRA / Ruckig | Paramétrage temporel et limites dynamiques, distincts du dessin de la courbe. Non intégrés ici. [TOPPRA](https://hungpham2511.github.io/toppra/), [Ruckig](https://docs.ruckig.com/tutorial.html). |

Une combinaison signifie des étapes avec des responsabilités précises, pas une
moyenne de courbes qui pourrait traverser un mur. Le contrôle de collision final,
les budgets, la révision de l'oracle et les endpoints restent communs.

## Validation

Voir les [mesures, régressions et images du 22 septembre](../test/benchmarks/reports/smoothing-algorithms-20260922/README.md).
La réussite des campagnes bornées n'est pas une garantie de fluidité universelle.
L'approche d'arrivée utilise désormais une loi en distance à la puissance 2/3,
avec anticipation des courbures terminales et limites dynamiques du contrôleur.
La conservation de l'élan entre actions et les contacts d'atterrissage restent
des obligations distinctes de KIN-001.
