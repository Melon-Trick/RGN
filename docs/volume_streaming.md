# Loaders Volume hôtes

L'ABI 1.49 expose le `NavigationStreamingSystem` C++ aux hôtes C/Java. Les
algorithmes de résidence et de publication restent natifs. Les chunks retiennent
leurs volumes ; une capture de monde reste utilisable après déchargement ou
fermeture du streaming.

```java
try (var streaming = sdk.streaming(s -> s
        .maximumLoadedChunks(256)
        .memoryBudgetBytes(512L * 1024 * 1024)
        .maximumConnectionGap(0.001F)
        .events(events))) {
    streaming.register(chunkId, bounds, estimatedBytes, request -> {
        try (var chunk = sdk.chunk(volumes)) {
            request.complete(chunk);
        }
    });
    long invoker = streaming.addInvoker(position, loadRadius, unloadRadius);
    streaming.update();
    try (var snapshot = streaming.captureSnapshot()) {
        // Requêtes directes et scheduler existants, sur la même génération native.
    }
}
```

Le callback est synchrone, peut effectuer des E/S et doit compléter la requête
une fois. La complétion retient immédiatement le payload ; son handle peut être
fermé avant le retour du callback. Une complétion C invalide ou répétée invalide
le chargement. Java refuse les requêtes échappées ou utilisées depuis un autre
thread. Les hooks `retain/release` gardent le callback jusqu'au retrait de son
inscription ou à la destruction du système.

Les appels sur un même système doivent être sérialisés. Le port C retourne
`NOT_READY` pour une opération concurrente ou réentrante ; Java interdit aussi
la fermeture pendant `update`. Le système natif reste retenu pendant les appels
hôtes. La publication utilise le registre et les snapshots existants.

Une erreur individuelle de loader produit un compteur et un événement d'échec,
sans transformer toute la mise à jour native en échec. Java signale l'exception
du callback après cette comptabilisation. Une tentative suivante peut réussir :
les exceptions ne contaminent pas les mises à jour ultérieures. Les trois
options de résidence et leurs défauts viennent du schéma commun et sont incluses
dans le contrôle de parité des builders.

La résidence est bornée par le nombre de chunks et leurs **estimations** d'octets,
pas par la mémoire totale du processus. Les rayons de chargement/déchargement
créent une hystérésis. Le sink partagé reçoit les événements réels de chunks,
comme ceux du scheduler et des registres déjà exposés.

Le contrat natif actuel de chunk contient des Volumes. Il n'existe pas de loader
Surface équivalent à porter : les providers Surface conservent leur ingestion
et leur contrat propres. Les archives binaires, la manipulation complète des
données de frontière et le routage grossier des chunks restent à exposer dans
le lot suivant ; ce port ne les remplace pas par des scènes JSON.

[Preuves](../test/benchmarks/reports/volume-streaming-20260917/README.md).
