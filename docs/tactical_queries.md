# Tactique native

ABI 1.63 : construction, graphe, visibilité et classement utilisent les mêmes
algorithmes C++ depuis C et Java. `SpatialQueries.tactical()` retient une source
Volume et renvoie un résultat possédé, même lorsque la construction échoue.
Ground/Surface et les providers hôtes sans Volume natif refusent cette façade,
comme les autres services de cette source spatiale.

```java
try (var spatial = volume.spatialQueries();
     var tactical = spatial.tactical(s -> s
         .maximumEnumeratedVoxels(100_000)
         .maximumRegions(256)
         .maximumVisibilityPairs(32_768)
         .buildVisibility(true))) {
    var status = tactical.info().status();
    var diagnostic = tactical.message();
    if (status == TacticalBuildStatus.SUCCESS) {
        var regions = tactical.regions();
        var candidates = tactical.findBest(q -> q
            .origin(agentPosition)
            .observers(observerPositions)
            .visibility(VisibilityPreference.PREFER_HIDDEN)
            .distanceWeight(1)
            .visibilityWeight(2)
            .spaceWeight(.25F)
            .maximumResults(8));
    }
}
```

Les builders C++ `tacticalBuildSettings` et `tacticalQuery` configurent les mêmes
valeurs. Les défauts viennent du schéma partagé ; aucune valeur opérationnelle
n'est changée par le port. Les identités des enums et champs/builders sont
contrôlées par la garde de parité.

Le résultat conserve tous les champs natifs : statut/message, identités
Volume/révision, régions avec bounds/centre/nombre de voxels, adjacences et
visibilités ordonnées, puis candidats avec score et nombre d'observateurs visibles.
Le classement est déterministe : score décroissant puis identité de région.
Les poids sont finis ; les poids négatifs natifs restent autorisés. Les trois
préférences sont ignorer la visibilité, préférer être visible et préférer être caché.
Un mode inconnu est refusé explicitement.

## Générations et ownership

Le graphe est une valeur capturée. Ses lectures restent possibles après fermeture
des handles sources ou modification du monde. Le classement, lui, consulte le
Volume retenu : un changement de sa révision produit `NOT_READY` en C/Java.
Avec une source issue d'un provider immuable, l'ancienne génération reste
utilisable après modification du Volume vivant. Reconstruire explicitement
le graphe pour adopter la nouvelle génération. Sérialiser les mutations et appels.

## Sens exact des limites

- `maximumEnumeratedVoxels` refuse une grille trop grande avant son énumération.
- `maximumRegions` limite les régions conservées **après** décomposition et
  sélection. Il ne borne pas le coût ni le pic mémoire de la décomposition.
- `maximumVisibilityPairs` contrôle les paires lorsque `buildVisibility` est actif.
  Désactiver la visibilité ne supprime pas le calcul des adjacences.
- `maximumResults` limite les candidats retournés après classement. Tous les
  candidats sont scorés ; ce n'est pas un budget d'évaluations.

Les budgets de construction n'admettent pas zéro : le résultat expose alors
`INVALID_SETTINGS`. Dépassement d'énumération/visibilité expose `BUDGET_EXCEEDED` ;
mutation détectée pendant construction expose `STALE_VOLUME`. Une construction
refusée ne permet pas le classement. L'ABI valide les plages avant toute copie.
La capacité de sortie du classement peut être limitée au nombre de régions,
même si le quota demandé est plus élevé.

Les régions tactiques représentent de l'espace libre pour l'algorithme natif.
Elles n'attestent ni l'accessibilité depuis l'agent, ni le passage de son corps.
Utiliser ensuite les requêtes d'accessibilité et l'oracle de mouvement appropriés.
