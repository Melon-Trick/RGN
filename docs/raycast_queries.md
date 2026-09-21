# Rayons et cônes — ABI 1.61

Les bindings appellent les raycasters C++ existants sur les sources de
[`SpatialQueries`](spatial_queries.md). Une source peut être un Volume vivant
ou une génération capturée. Les résultats possèdent leurs tableaux et restent
lisibles après fermeture des sources.

```java
try (var source = volume.spatialQueries();
     var ray = source.trace(start, end, s -> s.radius(0.4f).collectTraversal(true));
     var cone = source.castCone(s -> s.origin(start).direction(direction)
         .length(20).halfAngleRadians(0.5f).maximumResults(1_000))) {
    var collision = ray.info();
    var visited = ray.traversal();
    var occupied = cone.voxels();
}
```

Le C++ accepte `raycastQuery(start, end, callback)` et `coneCastQuery(callback)`
directement dans les surcharges de `trace` et `castCone`/`cast`. Les paramètres
sont exposés dans les structures C versionnées et les builders Java, sans
opération terminale supplémentaire.

## Résultats et repères

`RaycastResult.info()` fournit collision, fraction du segment, position, normale,
cellule, identité du Volume touché et compteurs de visites. L'identité vaut zéro
sans collision. `traversal()` garde les visites de tous les Volumes dans l'ordre
des sources ; `hitTraversal()` garde le parcours natif du résultat sélectionné.
Sur un rayon simple sans collision, ce dernier contient encore les cellules
visitées ; sur un rayon multi-Volumes sans collision, il est vide, conformément
au C++. Désactiver la collecte ne désactive pas le compteur de visites.

`traceAcross(additional, query)` et `castConeAcross(additional, query)` traitent
la source courante puis les sources supplémentaires. Chaque cellule est
qualifiée par son Volume. Les sources répétées restent répétées. Tous les
Volumes doivent partager un repère ; aucune transformation n'est implicite.

Le raycaster clippe le segment contre chaque Volume. Les intervalles extérieurs
ne sont pas considérés comme occupés : un rayon libre ne certifie donc ni la
couverture du monde ni la possibilité d'y naviguer. Une normale nulle est
possible, notamment pour une collision immédiate. Un rayon simple qui ne touche
pas les bornes conserve sa position de résultat native initiale ; utiliser le
flag de collision pour interpréter les autres champs.

## Quotas et refus

Le cône renvoie les cellules occupées, le nombre de cellules testées et le flag
natif de troncature. `maximumResults` borne la sortie, **pas** le nombre total
de tests ni le scratch d'énumération. Zéro est admis. Le mode multi-Volumes signale
aussi la troncature quand le quota est exactement atteint ; le mode simple ne la
signale que lorsqu'un résultat supplémentaire aurait été émis. Cette différence
historique est conservée et testée.

Une géométrie de cône invalide donne le résultat vide natif. Un rayon de corps
invalide donne un rayon bloqué natif. Les handles, versions, flags et plages C
invalides sont refusés avant copie des résultats. Java refuse les vecteurs non
finis et les quotas négatifs avant l'appel. Sérialiser fermeture et mutation des
sources avec les requêtes. Ground et Surface n'exposent pas ce service Volume.

Les overloads mutables et immuables des cônes délèguent à une seule implémentation.
Le décodage des coordonnées Java est commun aux résultats et aux projections.
Ces ports ne modifient ni la détection native ni les garanties physiques suivies
séparément dans KIN-001.
