# Planners hôtes

L'ABI 1.41 expose les descripteurs de recherche Volume et leur registre générationnel
en C et Java. Le callback, la requête et le writer de points sont ceux des plugins
et des providers ; l'adaptateur natif et le marshalling Java sont partagés.

```java
try (var planner = sdk.planners().builtin(SearchAlgorithm.LAZY_THETA_STAR);
     var path = planner.findPath(volume, query)) {
    // Lire le résultat natif.
}

try (var planner = sdk.planners().custom(p -> p.name("Recherche locale")
        .strategy(request -> {
            var world = request.volume().orElseThrow();
            return search(world, request.query(), request::cancelled);
        }));
     var registry = sdk.planners().registry()) {
    var token = registry.register(planner);
    try (var selected = registry.resolve(token).orElseThrow();
         var path = selected.findPath(volume, query)) {
        registry.unregister(token); // selected conserve son propriétaire.
    }
}
```

`search` représente l'algorithme de l'hôte : il retourne le `ProviderResult`
commun et respecte annulation, délai, budget et géométrie. Le framework ne
transforme pas une liste de points arbitraire en chemin physiquement certifié.

## Contrats

- Les cinq recherches intégrées sont disponibles. Le choix du descripteur intégré
  remplace l'algorithme de la requête ; ses autres paramètres restent transmis.
- Un planner hôte reçoit un snapshot Volume immuable : bornes, dimensions,
  résolution, révision, appartenance, occupation, clearance et centre de voxel.
  Modifier ou fermer la source ne détruit pas ce snapshot durant le callback.
- Les opérations `VolumeQueryView` sont limitées au thread et à la durée du callback.
  La politique de valeur reste possédée ; conserver une vue n'étend pas sa validité.
- `NavigationPlannerDescriptor` conserve son contexte via `lifetime`. Les réglages C
  copient le descripteur et son nom ; `retain/release` gardent l'état hôte vivant.
  Registre, handle initial et handles résolus ont des durées de vie indépendantes.
- Un token C encode index/génération et ne vaut que dans son registre d'origine.
  Java vérifie aussi l'identité du registre. Suppression et clear invalident les
  anciens tokens ; ils ne détruisent pas les planners déjà résolus.
- Les callbacks doivent supporter les appels concurrents. Ne pas concurrencer la
  destruction d'un handle avec ses opérations. Java refuse la fermeture réentrante
  du planner pendant sa requête, et le mélange de ressources issues de SDK distincts.
- `name()` et `algorithm()` restituent les métadonnées ; l'identité d'algorithme est
  absente pour un planner hôte. Les erreurs du callback ne deviennent pas des succès.

## Périmètre restant

Le writer commun transmet les points et métriques. Il n'expose pas encore toutes
les actions, corridors et métadonnées de `Path`. Les propriétaires de politiques
et d'observateurs sont invocables via les [services communs](query_services.md)
en ABI 1.42. Sans déclaration de prise en charge, leur présence reste refusée. Ce registre n'ajoute pas encore la compilation de pipelines Engine
ni leur flux d'événements à l'API hôte. Les loaders/archives et le consommateur de
modèles physiques dans l'éditeur restent suivis sous ARCH-001.

Les scènes de l'éditeur et le runner continuent d'utiliser leurs orchestrations
existantes. Cette extension ne change pas automatiquement l'algorithme sélectionné
par ces consommateurs.

Depuis l'ABI 1.43, le [transfert de résultat complet](host_path_results.md)
permet aussi de retourner un trajet natif sans le réduire à ses points. La
construction arbitraire des métadonnées reste un périmètre distinct.
