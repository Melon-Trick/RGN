# Réparation autonome de routes

ABI 1.58 : C++, C et Java invoquent le même `NavigationDynamicReplanner`.
Le service valide le suffixe restant, tente une reconnexion partielle bornée,
puis déclenche une recherche complète si nécessaire. Il conserve le chemin
d'entrée ; le résultat et les copies de son chemin sont possédés indépendamment.

```cpp
auto limits = replanSettings([](auto& s) {
    s.maximumValidatedSegments(64).maximumRepairCandidates(16).enablePartialReplan(true);
});
auto result = NavigationDynamicReplanner{}.repair(volume, path, position, goal, query, limits);
```

```java
try (var result = volume.repair(path, PathQuery.between(position, goal), s -> s
        .maximumValidatedSegments(64).maximumRepairCandidates(16).enablePartialReplan(true))) {
    var diagnostics = result.info();
    var optionalPath = result.path();
    if (optionalPath.isPresent()) {
        try (var repaired = optionalPath.get()) {
            // Consommer repaired ; diagnostics conserve les compteurs natifs exacts.
        }
    }
}
```

Les trois valeurs par défaut proviennent du schéma commun. `maximumValidatedSegments`
et `maximumRepairCandidates` doivent être positifs ; les budgets de recherche,
le rayon et les politiques proviennent de la requête habituelle.

En C, `rgn_navigation_volume_repair` renvoie un propriétaire `RgnNavigationReplan`.
Un appel ABI réussi peut contenir une recherche refusée : lire `RgnReplanInfo.status`,
`level` et le message. Les niveaux sont `LOCAL_AVOIDANCE`, `PARTIAL_REPLAN`,
`FULL_REPLAN`, `FAILED`. Le premier signifie réutilisation validée de la route ;
il ne lance pas un solveur d'évitement d'agents. Les compteurs indiquent les segments
validés, candidats essayés, points réutilisés, indice de reconnexion et nœuds explorés.

Ce service porte sur une route **mono-Volume**. Les captures de corridors providers,
actions locales et discontinuités sont refusées avant réécriture : leur provider
ou Engine d'origine doit les replanifier. Ce refus est conservé dans les trois API.
La validation géométrique ne certifie pas les contacts ni toute la physique d'exécution.

Si une politique Java échoue après la création d'un résultat natif, l'adaptateur
commun libère le propriétaire avant de remonter l'exception et sa cause hôte.
Ce contrat couvre également les estimations et chemins directs.

[Tests, visualisation native et limites](../test/benchmarks/reports/replan-api-20260921/README.md).
