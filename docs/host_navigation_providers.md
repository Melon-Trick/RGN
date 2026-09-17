# Providers hôtes — ABI 1.40

C++, les plugins C et les providers créés par l'ABI hôte utilisent le même
`INavigationProvider`. L'adaptateur partagé copie le descripteur, son nom, ses
bornes et ses capacités. Il retient le propriétaire des callbacks jusqu'à la
libération du dernier handle ou de la dernière inscription dans l'Engine.

## Java

```java
try (var provider = sdk.provider(p -> p
        .name("Mon provider")
        .domain(NavigationDomains.identifier("mon-monde.navigation"))
        .bounds(bounds)
        .capabilities(capabilities)
        .revision(world::revision)
        .strategy(planner::findPath))) {
    var region = engine.addProvider(provider);
    try (var path = provider.findPath(start, goal, q -> q.corridor(128))) {
        consume(path);
    }
}
// L'Engine conserve son propre propriétaire après la fermeture du handle.
```

`ProviderStrategy.findPath(ProviderRequest)` reçoit les 30 valeurs de
`PathQuery`, plus les poids de pente et d'action. Le snapshot de valeurs peut
être conservé. `cancelled()` et `remainingNanoseconds()` ne sont utilisables que
sur le thread du callback, pendant son invocation. Les callbacks et leur état
partagé doivent supporter les requêtes concurrentes.

`ProviderResult` possède sa liste de points, son statut et ses compteurs.
Le writer natif vérifie positions, directions, vitesses, dégagements, coût et
longueur. Un échec ne publie aucun trajet. Les exceptions Java de recherche ou
de révision reviennent comme échecs explicites ; fermer un provider pendant son
propre callback synchrone est refusé. Les ressources de deux SDK distincts ne
peuvent pas être mélangées.

## C et C++

`bts_navigation_provider_create` prend `BtsNavigationProviderSettings`, qui
référence un `BtsPluginProviderDescriptor` et des hooks `retain`/`release`
appairés. Les structures de configuration sont empruntées pendant la création ;
les données pointées par les callbacks doivent être couvertes par le propriétaire
retenu. Les hooks ne doivent pas lever d'exception. Recherche directe,
destruction et inscription Engine complètent les quatre nouvelles fonctions.

Les providers C++ implémentent le contrat existant. `queryRevision()` retourne
une identité de publication vérifiée ou `std::nullopt` en cas d'échec. Son
implémentation par défaut reprend `revision()` pour préserver les providers
existants. Les caches, captures multi-domaines, validations de routes et
publications de liens ne traitent plus un échec comme la révision zéro.

Les repères mobiles suivent une génération de requête lorsque leur pose **ou**
la publication locale change. Les callbacks locaux sont invoqués hors du verrou
du repère. Leur `revision()`/`queryRevision()` identifie cette publication
combinée ; `state().revision` reste la génération de pose. Deux invalidations manquantes sont reproduites avec la bibliothèque
`f442e073` puis corrigées.

L'API plugins 1.3 ajoute `checked_revision` en fin de descripteur. Elle reste
compatible avec les descripteurs 1.0–1.2, y compris leur taille plus courte.
Le callback historique `revision` reste accepté. Une déclaration de capacités
de header nul reste inconnue, sans interpréter sa charge utile.

## Limites de ce port

Le writer publie des points et compteurs ; il n'expose pas encore la totalité
de `Path` (actions, discontinuités, topologie et oracles retenus). Les politiques
spatiales utilisent les [services communs](query_services.md) depuis l'ABI 1.42 ;
les services historiques de voxels et l'observation exigent un planner Volume.
Les capacités inconnues ne constituent pas une certification de corps ou de
physique. L'inspection d'un provider personnalisé reste explicitement indisponible
via l'implémentation par défaut.

Les [planners hôtes](host_navigation_planners.md) sont exposés depuis 1.41.
Restent les ports de loaders et archives, ainsi que le
consommateur des modèles physiques dans l'éditeur. Les callbacks ne sont pas
sérialisés dans une scène JSON. Ces migrations restent suivies sous ARCH-001.

[Validation et preuves](../test/benchmarks/reports/provider-host-20260917/README.md).

Depuis l'ABI 1.43, le [transfert de résultat complet](host_path_results.md)
permet aussi de retourner un trajet natif sans le réduire à ses points. La
construction arbitraire des métadonnées reste un périmètre distinct.
