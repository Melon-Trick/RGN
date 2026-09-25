# Courbes d’action pures — ABI 1.96

`NavigationActionTrajectory` décrit une courbe immuable dans le temps. Elle
renvoie position, vitesse et accélération sans déclencher de callback d’action,
modifier un corps ou dépendre d’un axe de gravité imposé. Le contrat sert aussi
aux sauts, chutes et rails de Studio, dont l’ancienne évaluation a été retirée.

```cpp
auto curve = makeActionTrajectory({}, {4, 0, 0}, 0, [](auto& physics) {
    physics.motion(NavigationTransitionMotion::ballistic)
        .durationSeconds(2).gravity({0, 0, -2})
        .entryDirection(Vec3{2, 0, 2}.normalized()).maximumSpeed(3);
});
if (curve) {
    auto sample = curve->sample(1); // position (2,0,1), vitesse (2,0,0)
}
```

```java
try (var curve = sdk.actionTrajectory(Vec3.ZERO, new Vec3(4, 0, 0), 0,
        physics -> physics.motion(NavigationTransitionMotion.BALLISTIC)
            .durationSeconds(2).gravity(new Vec3(0, 0, -2))
            .entryDirection(new Vec3(1, 0, 1)).maximumSpeed(3))) {
    var sample = curve.sample(1);
}
```

La surcharge reçoit aussi une `NavigationLinkConstraint` existante. C utilise
`bts_action_trajectory_create/sample/destroy`, avec le descripteur de départ
`BtsMotionPlanActionInfo` et ses points guides. Le budget de points est explicite
et contrôlé avant copie. Java possède le handle natif et ne recalcule pas la courbe.

Deux stratégies sont séparées :

- **Ballistique** : durée et gravité fournies, vitesse de lancement calculée
  pour joindre les endpoints ; enveloppe de vitesse initiale et directions vérifiées.
- **Guidée** : rail parcouru à vitesse constante ; durée explicite ou déduite
  de sa longueur et de la vitesse maximale. Les points consécutifs répétés sont
  supprimés. Au coude, la dérivée est celle du segment sortant.

Le dernier échantillon garde la vitesse précédant le contact. Une réception,
un freinage ou une occupation immobile doivent être traités explicitement par
l’exécuteur. Hors de `[0, durée]`, le temps est refusé. Le rail n’affirme pas une
accélération physiquement réalisable au coude. Ni sa géométrie ni son échantillonnage
ne certifient collisions, support, capacité d’un modèle ou réservation : Studio
conserve ses contrôles corporels et l’hôte SDK doit fournir les siens.

Une action non contrainte, notamment une téléportation, n’est pas transformée
en ligne droite ; la factory native la refuse et C/Java renvoient `NOT_SUPPORTED`.
C++ permet une autre stratégie immuable en implémentant `duration()` et `sample()`.
L'ABI 1.96 expose aussi les stratégies hôtes C/Java :

```java
try (var curve = sdk.actionTrajectory(2, seconds -> new MovementState(
        new Vec3(seconds * seconds, 0, 0), new Vec3(2 * seconds, 0, 0),
        new Vec3(2, 0, 0), Vec3.FORWARD, Vec3.UP))) {
    var sample = curve.sample(1);
}
```

La durée et la stratégie sont retenues ensemble. Le callback doit être pur,
déterministe, continu et sûr en concurrence ; il ne doit pas piloter le corps
réel. C utilise `BtsActionTrajectoryCallbacks` avec `bts_action_trajectory_custom`.
Les hooks retain/release sont présents ensemble dès que `user_data` est non nul ;
un callback sans données peut les omettre. Java réutilise le
registre de callbacks du SDK et empêche la fermeture réentrante du handle
pendant un échantillonnage. Une exception hôte remonte avec sa cause, sans
empoisonner l'appel suivant. Un temps ou un état invalide ne publie aucun résultat.
La création retient le callback mais ne l'évalue pas.

La composition des routes réservées reste à raccorder. Les stratégies sont
partagées dans les trois API ; leurs
points d’entrée ne créent ni lien ni exécution `NavigationActionSystem`.

La configuration C++ commune vit dans `planning/core/navigation_link_physics.h` ;
l’ancien include sous `engine/configuration` reste compatible. Les couches motion
et planning ne dépendent pas d’Engine. [Preuves](../test/benchmarks/reports/action-trajectories-20260925/README.md).
