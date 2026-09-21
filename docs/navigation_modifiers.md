# Modificateurs partagés — ABI 1.55

`NavigationModifierSystem` conserve des zones sémantiques, leur révision et un
historique borné d'invalidation. Ses snapshots sont immuables ; une politique
retient sa génération après édition ou destruction du magasin. Les règles
restent natives : union des bits d'usage, maximum des coûts actifs, multiplicateur
entre 1 et 15. Les identités extensibles restent le sujet distinct de SEM-001.

`NavigationModifierQueryFilter` implémente maintenant `NavigationQueryPolicy`
et conserve le contrat historique `NavigationQueryFilter`. Le premier utilise
les positions communes à Ground, Surface et Volume ; le second convertit les
coordonnées voxel. Les deux partagent la même admission des usages.

```cpp
auto region = modifierVolume(bounds, [](auto& setup) {
    setup.costMultiplier(3).usageFlags(4).enabled(true);
});
NavigationModifierSystem modifiers(4096);
auto id = modifiers.add(region);
auto usage = usagePolicy([](auto& setup) { setup.blocked(4); });
options.customPolicy(std::make_shared<NavigationModifierQueryFilter>(
    modifiers.snapshot(), usage));
```

```java
try (var modifiers = sdk.modifiers(4096)) {
    long id = modifiers.add(ModifierVolume.at(bounds).costMultiplier(3).usageFlags(4));
    try (var snapshot = modifiers.snapshot();
         var policy = snapshot.policy(UsagePolicy.defaults().blocked(4));
         var path = provider.findPath(start, goal, query -> query.customPolicy(policy))) {
        // Consommer le trajet, ou recevoir NO_PATH si les usages le refusent.
    }
}
```

Java conserve directement la politique native via `RetainedQueryPolicy` ; aucun
callback Java par expansion n'est nécessaire. Les requêtes, pipelines et tâches
asynchrones passent par le marshalling commun et retiennent leur propre référence.
La fermeture ou le mélange de deux bibliothèques suit les gardes `NativeResource`.
Les appels explicites `evaluate` utilisent le contexte spatial commun.

L'ABI expose ajout, remplacement, retrait, clear, révision, invalidation de Path,
capture, copie des régions, échantillonnage et création de politique. Les entrées
incohérentes sont refusées ; une identité absente donne `NOT_READY`. Le budget
d'historique est explicite ; zéro entraîne une invalidation conservatrice.

Les zones échantillonnent **la destination de l'arête dans le repère du provider**.
Elles ne découpent pas les polygones et ne sont pas des obstacles physiques balayés.
Le coût d'une recherche avec politique peut différer de la longueur géométrique
après post-traitement ; les tests comparent des politiques homogènes.

La parité vérifie les champs, builders et 284 entrées C. Les contrats couvrent les
trois domaines, les deux directions, l'ancien filtre Volume et la rétention.
[Validation](../test/benchmarks/reports/modifiers-20260921/README.md).
