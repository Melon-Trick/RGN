# Services des providers — ABI 1.57

Le propriétaire `NavigationProvider` expose directement les opérations du contrat
C++ `INavigationProvider`. C et Java appellent le provider retenu ; ni un Engine
intermédiaire ni une interprétation de son identifiant de domaine ne sont nécessaires.

```java
try (var provider = volume.captureProvider()) {
    var declaration = provider.info();
    var capabilities = provider.queryCapabilities();
    var image = provider.inspect(s -> s.maximumPrimitives(500));
    try (var estimate = provider.estimatePath(PathQuery.between(start, goal))) {
        var metrics = estimate.info();
        // estimate.path() fournit une copie indépendante si le backend a déjà calculé la route.
    }
    try (var path = provider.findPath(start, goal);
         var constraint = provider.captureMotionConstraint(path)) {
        boolean safe = constraint.permitsSegment(start, goal, .2F);
    }
}
```

- `info()` conserve domaine, bornes, validité, révision ordinaire et révision
  vérifiée optionnelle. Une révision indisponible ne devient pas un zéro valide.
  Une capture immuable peut légitimement déclarer zéro pour sa révision de cache ;
  la génération du monde reste dans l’inspection, les chemins et les oracles.
  Les champs ne constituent pas une transaction atomique sur un provider hôte mutable.
- `queryCapabilities()` lit la déclaration réelle ; un provider personnalisé
  étiqueté « Volume » n’hérite pas implicitement des capacités du moteur volumique.
- `inspect()` partage requête, budgets, statuts, disponibilité et primitives
  avec les autres sources. Java implémente `InspectableNavigation`.
- `estimatePath()` conserve statut exact, coût, endpoint réellement atteint,
  incertitude de projection, message et chemin éventuellement matérialisé.
  Une absence de route est un résultat ; une erreur de transport ABI reste une
  exception. Lire ou copier le chemin conservé ne relance aucune recherche.
- `captureMotionConstraint()` retient l’oracle de la génération exacte du chemin.
  Une source périmée ou une capacité absente donne `NOT_SUPPORTED`, sans oracle
  permissif de remplacement. L’oracle survit aux façades du provider, du chemin
  et du monde. `preferredRoom` fournit un score de confort, pas un certificat.

Volume fournit actuellement ce port de capture. Ground construit son oracle
depuis les cellules du corridor dans `MotionPlan`, avec une déviation de surface
et un budget de triangles explicites ; son port direct sans ces paramètres reste
indisponible. Surface ne fournit pas encore de certificat corporel (SURF-001).
Les providers hôtes sans extension d’inspection/oracle retournent la capacité
absente ; exposer leur déclaration n’ajoute pas de nouveaux callbacks hôtes.

Un oracle retenu implémente aussi `TrajectoryConstraint` en Java. Les connexions
guidées reconnaissent ce propriétaire et empruntent directement ses callbacks
natifs pendant l’appel, avec garde de durée de vie et de bibliothèque. Il n’y a
pas de retour Java par segment. Les oracles réellement fournis par l’hôte gardent
leurs upcalls et la restauration des exceptions d’origine.

L’ABI conserve ses préfixes et possède 309 fonctions. Les identités des huit
résultats de recherche sont contrôlées C++/C/Java ; les codecs de métadonnées,
inspection, capacités, requêtes, ownership et texte sont partagés.
[Preuves](../test/benchmarks/reports/provider-services-20260921/README.md).
