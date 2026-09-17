# Pipelines compilés

Le compilateur C++ résout et retient une implémentation et ses politiques une fois.
Les registres natifs et le nouveau port hôte utilisent la même étape de compilation.
La configuration est copiée ; les callbacks sont partagés, avec leur durée de vie.
Une politique invalide est refusée avant création. Un pipeline ne fige pas le monde :
chaque exécution utilise le Volume fourni et de nouveaux endpoints.

```java
try (var planner = sdk.planners().builtin(SearchAlgorithm.A_STAR);
     var pipeline = planner.compile(q -> q.corridor(128).observer(observer)
         .callbacks(p -> p.filter(context -> allowed(context))))) {
    try (var path = pipeline.findPath(volume, start, goal)) { consume(path); }
}
```

Le pipeline reste valide après fermeture des handles de planner, registre et
observer. Le callback doit donc rester thread-safe. Les callbacks d'observation
conservent leur contrat observationnel ; les échecs de politiques invalident
la requête. Ce compilateur est celui de Volume ; il ne transforme pas les planners
Volume en providers Ground/Surface ni en routeur multi-domaines.

ABI 1.45 : `pipeline_create`, `pipeline_destroy`, `pipeline_find_path`, ajoutés
en fin de table (183 fonctions, 1 496 octets). Aucun préfixe déplacé.
[Validation](../test/benchmarks/reports/query-pipeline-20260917/README.md).
