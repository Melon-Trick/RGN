# Observateurs de recherche

ABI 1.44 expose le même `NavigationQueryObserver` retenu que les algorithmes C++.
`QueryOptions::observe(owner)` et `QuerySetup.observer(owner)` attachent la
télémétrie indépendamment des politiques de chemin et de leur identité de cache.

```java
try (var observer = sdk.observer((source, voxel, cost) -> record(source, voxel, cost))) {
    var query = PathQuery.between(start, goal, q -> q.observer(observer));
    try (var path = volume.findPath(query)) { consume(path); }
    observer.checkFailure();
}
```

Les callbacks peuvent être invoqués depuis plusieurs workers. Ils doivent être
thread-safe et ne doivent ni modifier ni réentrer le monde interrogé. Ils sont
observationnels : une exception Java est retenue pour `checkFailure()` et ne
modifie pas le chemin. Le handle peut être fermé après admission asynchrone ; le
worker garde son propriétaire jusqu'à libération de la requête. Fermer le handle
ne retire pas un observateur déjà admis. Un nouvel appel avec un handle fermé ou
issu d'une autre instance SDK est refusé. La fermeture réentrante pendant un appel
synchrone est refusée.

En C, `BtsNavigationObservedPathQuery` contient le préfixe historique de 200 octets
puis le handle d'observer. Initialiser `path` avec `BTS_NAVIGATION_PATH_QUERY_INIT`,
mettre `path.struct_size = sizeof(BtsNavigationObservedPathQuery)`, et passer
`&request.path`. Les requêtes asynchrones ont leur propre champ terminal
`observer`. Les champs de priorité et de budget restent à leurs anciens offsets.
Le préfixe embarqué dans les plugins ne change pas. L'Engine et les providers
reçoivent le même contrat via la conversion partagée ; un domaine sans capacité
observation doit le refuser explicitement.

Validation locale Windows ARM64 : les cinq algorithmes Volume, les deux sens,
la rétention asynchrone, les erreurs et les gardes Java sont couverts par
`JavaQueryObserverTest`. `query-observer` couvre l'ancien préfixe et la destruction
du handle depuis le callback C. Les contrats de plugins et services passent.
La campagne globale du lot reste distincte de ces contrats ciblés.

[Preuves retenues](../test/benchmarks/reports/query-observer-20260917/README.md).
