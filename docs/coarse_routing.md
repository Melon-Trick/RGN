# Topologie et routage grossier

Le graphe natif `NavigationConnectivityGraph` est exposé par
`sdk.connectivity()` et l’ABI 1.51. Il utilise des régions bornées et des
portails dirigés. Le streaming expose le même résultat avec `streaming.route`.

```java
try (var topology = sdk.connectivity()) {
    topology.rebuild(nodes, 0.1f); // Adjacence géométrique native.
    var route = topology.route(startPosition, goalPosition);
    var reverse = topology.route(goalNodeId, startNodeId);
    var info = topology.info();
}
```

`rebuild(nodes, portals)` remplace l’adjacence géométrique par les connexions
explicites de l’hôte. Chaque portail comporte ses identités source/destination,
endpoints, coût et payload. Les endpoints doivent appartenir aux régions
correspondantes. Un échec conserve la génération précédente. Les copies
`nodes()` et `portals()` permettent l’inspection ; `info()` lit les compteurs
et leur génération sans copier les tableaux.

`TopologyPortal` est aussi accessible depuis `PathData.Portal.topology()`
et son constructeur `Portal(topology, pathPoint)`. Les conversions natives
et Java de ce préfixe sont partagées. Les anciens champs et constructeurs
de `PathData.Portal` restent disponibles.

## Résultat et limites

- `CoarseRoute` contient les nœuds ordonnés, portails, coût estimé et génération.
  Le résultat Java est une valeur indépendante ; le handle C est possédé.
  Remplacer ou détruire le graphe n’altère pas les routes déjà retournées.
- L’absence de route produit `NO_PATH`. Les entrées invalides produisent
  `INVALID_ARGUMENT`. Les getters C de plages vérifient toute la requête
  avant d’écrire, avec le même contrat que les lecteurs de corridors.
- `streaming.route` s’appuie sur les **descripteurs enregistrés**, même si
  les chunks sont déchargés. Il ne déclenche aucun loader.
- Une route grossière oriente la recherche détaillée. Elle n’atteste pas
  qu’un corps peut traverser les régions ou que leurs données sont chargées.
- Les appels séparés d’inspection d’un graphe peuvent voir différentes
  générations ; sérialiser cette inspection avec les mutations. Les snapshots
  de route déjà retournés ne nécessitent pas cette synchronisation.
- Le port C refuse les opérations concurrentes sur un même propriétaire par
  `NOT_READY`. Cette admission ne remplace pas la synchronisation requise
  pour la destruction des handles.

[Contrats et rejouages Windows ARM64](../test/benchmarks/reports/coarse-routing-20260917/README.md).

Le graphe peut aussi alimenter [LPA* et les flow fields](incremental_routes.md).
`NavigationConnectivity.incremental(...)` retient le graphe, répare ses coûts
après `refresh(goal)` et refuse les résultats périmés. Ce service ne charge
pas les chunks et ne remplace pas les requêtes géométriques des providers.
