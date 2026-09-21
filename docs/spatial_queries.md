# Requêtes spatiales — ABI 1.60

`NavigationSpatialQuery` fournit les tests de navigabilité, la projection au centre
d'une cellule libre et l'échantillonnage déterministe. C et Java appellent ce même
service ; ils ne recalculent pas les résultats dans le binding.

```java
try (var spatial = volume.spatialQueries()) {
    var projected = spatial.project(position, s -> s
        .agentRadius(0.4f).maximumProjectionDistance(3)
        .maximumVisitedVoxels(20_000));
    var samples = spatial.randomNavigable(bounds, 16, s -> s
        .agentRadius(0.4f).randomSeed(42).randomAttemptBudget(2_000));
}
```

Le C++ configure les mêmes valeurs avec `spatialQuerySettings([](auto& s) { ... })`.
Les valeurs initiales viennent du schéma partagé, y compris la graine historique.
Les opérations par lots conservent l'ordre et une entrée vide pour chaque
projection manquante. Le résultat donne position, cellule source et distance.
Une projection n'est ni un calcul de route ni une preuve de connectivité.

## Source et durée de vie

- `volume.spatialQueries()` retient le Volume vivant et observe ses éditions.
  Sérialiser éditions, lectures et fermeture comme pour les requêtes directes.
- `provider.spatialQueries()` retient la génération du provider Volume. Une
  capture reste inchangée après édition et fermeture du Volume d'origine.
- Fermer le handle source ne détruit pas les données retenues par le service.
  Fermer le service après usage. Ground, Surface et les providers hôtes qui
  déclarent seulement le domaine Volume répondent `NOT_SUPPORTED`.

## Limites et erreurs

La navigabilité évalue occupation et clearance avec le rayon demandé ; rayon
invalide ou point non fini produit `false`, conformément au C++. La configuration
de projection exige des distances finies positives ou nulles et des quotas
strictement positifs. Une projection sans résultat retourne `NOT_READY` en C,
`Optional.empty()` en Java. Une recherche aléatoire peut fournir moins de points
que demandé, en particulier si son budget de tentatives est atteint.

Le C reçoit un tableau de sortie de la taille demandée ; `random` renvoie son
nombre réel d'éléments. Les tableaux ne sont pas partiellement écrits en cas de
requête invalide ou d'échec d'allocation. Les buffers au-delà du résultat restent
intacts. La taille et la version du résultat scalaire doivent être initialisées.

`scratchBudget(ledger)` fournit une admission mémoire pendant l'appel, sans
transférer la propriété du ledger Java. Un refus produit `BUDGET_EXCEEDED` ; une
panne d'allocation système produit `OUT_OF_MEMORY`. Le ledger couvre le scratch
de projection, **pas** les vecteurs retournés ni les caches de clearance. En C++,
`scratch(resource)` accepte aussi un allocateur PMR personnalisé : son pointeur
et ses callbacks d'allocation restent une capacité native, pas un objet Java.

[Inventaire global](extensibility_audit.md). Les tests spatiaux ne certifient pas
les contacts physiques, les raycasts détaillés ou l'admission mémoire globale.
