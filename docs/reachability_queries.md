# Accessibilité et échantillonnage de routes

ABI 1.62. `SpatialQueries` réutilise les sources Volume vivantes ou les générations
capturées des [requêtes spatiales](spatial_queries.md). Ground, Surface et un provider
hôte sans Volume natif refusent cette façade ; leurs requêtes de trajet restent disponibles.

`pathLength` et `pathLengths` renvoient la longueur d'une route complète, avec les
mêmes `QueryOptions` / `PathQuery`, politiques personnalisées, observateurs et
budgets que la recherche native. Un trajet partiel reste un échec d'accessibilité,
même si sa production est autorisée dans la requête. Une absence ne distingue pas
obstacle, limite de recherche ou refus de politique : demander un trajet complet
si le diagnostic détaillé est nécessaire. Ce contrat suit les règles natives de
projection des endpoints ; il ne certifie pas un contact physique au point demandé.

```java
var query = PathQuery.between(start, goal);
try (var spatial = volume.spatialQueries()) {
    var length = spatial.pathLength(query);
    var lengths = spatial.pathLengths(query, destinations);
    var reachable = spatial.randomReachable(
        start, bounds, 32, q -> q.settings(query), s -> s.randomSeed(42));
}
```

Les lots conservent ordre et absences. Ils utilisent `query.start` comme origine ;
`query.goal` n'intervient pas. Chaque recherche a son propre budget d'expansion.
Il n'y a pas de budget temporel agrégé implicite pour l'ensemble du lot.
Les callbacks et leur propagation d'erreur utilisent `NativeQueries` comme les
autres appels : la cause Java d'origine est conservée.

`randomReachable` génère au plus le nombre demandé de candidats avec le service
spatial puis conserve ceux auxquels une route complète mène. Il ne remplace pas
les candidats refusés. La graine, les tentatives et le rayon de génération viennent
de `SpatialQueryConfig` ; les contraintes de recherche viennent de `PathQuery`.
Configurer les deux rayons lorsqu'un même gabarit est souhaité. Le ledger de
scratch spatial ne couvre ni les recherches ni les tableaux de résultats.

En C++, `NavigationReachabilityQuery` consomme directement `QueryOptions` et
`NavigationSpatialQuerySettings`, configurables par les builders déjà partagés.
En C, les entrées `spatial_path_length`, `spatial_path_lengths` et
`spatial_random_reachable` renvoient des valeurs possédées par l'appelant ; les
dimensions des tableaux sont vérifiées avant écriture. Les handles et sources
doivent rester valides et ne pas être modifiés pendant les appels.

## Échantillons géométriques

`NavigationPath.sample(spacing, maximumSamples)` délègue à la surcharge bornée de
`NavigationReachabilityQuery::samplePath`. L'ABI crée un résultat possédé,
indépendant du Path, avec lecture du nombre et copie par plages ; Java le convertit
en liste immuable et le libère même en cas d'échec de conversion.

Le pas est une distance d'arc positive finie ; les extrémités sont incluses et le
reste de distance passe d'un segment au suivant. L'admission estime le nombre
complet d'échantillons, extrémités comprises : quota insuffisant donne
`BUDGET_EXCEEDED` en C/Java et `std::length_error` en C++. Les chemins invalides
(coordonnées non finies) sont refusés par l'ABI. Un Path vide produit une liste vide.

La progression utilise un indice et une distance indépendante des coordonnées
float. À grande échelle, plusieurs échantillons peuvent donc avoir la même
position représentable ; le calcul termine. L'interpolation inclut les segments
d'action : elle ne remplace pas la trajectoire, son oracle de collision ni
l'exécution d'un saut ou d'une téléportation.
