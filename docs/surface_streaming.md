# Streaming Surface — ABI 1.52

Le port C/Java consomme directement `SurfaceNavigationRuntime`. Il partage
les requêtes et résultats Path, les providers retenus et les invokers avec les
autres domaines. Le chargement fournit des triangles ; il ne réimplémente ni
la construction du graphe Surface ni le routage en Java.

```java
try (var surfaces = sdk.surfaceStreaming(s -> s
        .maximumLoadedTiles(32)
        .memoryBudgetBytes(64 * 1024 * 1024)
        .transitions(t -> t.maximumGap(0.02F).bidirectional(true)))) {
    surfaces.register(7, bounds, estimatedBytes,
        SurfaceNavigationConfig.configure(s -> s
            .maximumProjectionDistance(1).maximumTriangles(100_000)),
        () -> loadTriangleMesh());
    long invoker = surfaces.addInvoker(position, 32, 48);
    surfaces.update();
    try (var route = surfaces.findPath(start, goal, q -> q.radius(0))) {
        // Même Path, points et corridors que les autres sources de navigation.
    }
}
```

C++ configure les mêmes champs sans appel terminal :

```cpp
SurfaceNavigationRuntime surfaces(surfaceStreamingSettings([](auto& s) {
    s.maximumLoadedTiles(32).memoryBudgetBytes(64 * 1024 * 1024)
        .transitions([](auto& t) { t.maximumGap(0.02F).bidirectional(true); });
}));
```

Inclure `engine/configuration/surface_streaming_setup.h`. Le C utilise les
structures `BtsSurfaceStreamingSettings` / `BtsSurfaceTileSettings` et leurs
macros d'initialisation. La politique de transitions expose distance, retrait
des endpoints, coûts, budgets de paires/transitions, action optionnelle,
directionnalité, validation des endpoints et correspondance des domaines.

Les callbacks sont retenus jusqu'au retrait du descripteur ou à la fermeture.
En C, la requête de chargement est empruntée : `surface_load_complete` copie
les triangles avant retour et refuse un deuxième achèvement. Le budget de
triangles s'applique avant cette copie. Java reçoit/retourne des valeurs et
n'expose pas cette requête native. Un retour `null` refuse un chargement.

Les opérations sur un runtime doivent être sérialisées. Une réentrée depuis
son loader retourne `NOT_READY` ; la fermeture Java pendant un emprunt est
refusée. L'opération C retient son propriétaire jusqu'à son retour. Les erreurs
des loaders sont comptabilisées par le runtime ; Java transmet leur cause
après cet appel, sans contaminer le prochain essai.

`tile(id)` conserve la génération comme provider commun ; `findPath` produit
un Path possédé. Tous deux survivent au déchargement, à la reconstruction et
à la destruction du runtime. Une reconstruction échouée garde la génération
précédente. `project` renvoie une valeur indépendante ou l'absence de support ;
l'identité de patch reste locale à sa tuile.

`Bounds3` suit désormais `Aabb` : des bornes planes ou ponctuelles sont
valides. La création d'un Volume conserve séparément l'exigence d'épaisseur
positive sur les trois axes.

Surface reste un domaine à support ponctuel : un rayon positif est refusé,
pas ignoré (**SURF-001**). Le budget de résidence additionne les estimations
des tuiles ; il ne borne pas le RSS total (**PUB-001**). Une action dans la
politique nomme une transition et ne fournit pas d'exécution physique.

La table ajoute 15 entrées : 257 fonctions, 2 088 octets sur 64 bits.
Les anciens offsets, le préfixe de requête et l'ABI plugin 1.4 sont conservés.
Java requiert 1.52. Les tests vérifient rétention, refus, reconstruction,
trajets inversés, hystérésis, budgets, layouts et erreurs de callbacks.

[Résultats complets et limites](../test/benchmarks/reports/surface-streaming-20260918/README.md).
