# Suivi autonome de trajectoire

ABI 1.64 : `SpatialQueries.tracker()` retient sa source Volume et délègue au
`NavigationTrajectoryTracker` C++. Il projette une observation sur la courbe,
retargete son extrémité lorsque la cible a assez bougé, ou demande un nouveau
calcul. Il ne lance pas de recherche et ne déplace pas l'acteur.

```java
try (var spatial = volume.spatialQueries();
     var tracker = spatial.tracker(s -> s
         .maximumDeviation(.5F)
         .targetMovementThreshold(.25F)
         .projectionSpacing(.125F)
         .maximumProjectionSamples(4096))) {
    var result = tracker.update(trajectory, observedPosition, desiredTarget);
    // CURRENT / RETARGETED : poursuivre le suivi de la courbe retenue.
    // REPLAN_REQUIRED : demander une nouvelle route au service de navigation.
}
```

Le builder C++ `trajectoryTrackingSettings` configure les mêmes quatre champs.
C utilise `RgnTrajectoryTrackingSettings`. Valeurs par défaut, unités, modes et
layouts sont contrôlés ensemble. Aucun appel terminal `build()` n'est nécessaire.

## Décisions et état

- `CURRENT` : la cible reste sous le seuil depuis la dernière cible acceptée.
- `RETARGETED` : le fitter natif a accepté et remplacé la courbe atomiquement.
- `REPLAN_REQUIRED` : révision périmée, écart trop important ou retarget refusé.
- `INVALID` : observation/trajectoire invalide ; également l'état initial/reset.

`info()` conserve la dernière décision, distance projetée et déviation.
L'hystérésis est cumulative depuis la dernière cible **acceptée** ; une tentative
refusée ne devient jamais la référence. `reset()` efface l'ancrage et la projection
sans modifier la trajectoire. Une observation invalide ou une révision périmée
conserve les dernières valeurs de projection : le statut reste indispensable.

La projection est un échantillonnage discret de toute la longueur, pas une
recherche exacte du point le plus proche. Le quota limite le nombre de samples ;
un quota de un teste le départ. Le calcul borne le nombre avant conversion en
entier, même avec un espacement positif extrêmement petit. Les quotas de fit et
la stratégie de lissage restent ceux de la trajectoire initiale.

## Sources, callbacks et limites

Le tracker survit à la fermeture des handles spatiaux/providers sources. Une
source vivante détecte les modifications du Volume ; une source capturée conserve
sa génération. La trajectoire doit appartenir au même runtime Java. Les appels
sont sérialisés avec les mutations ; ce contrat n'est pas un verrou multi-thread.
Ground/Surface refusent la création du service spatial Volume, explicitement.
Cette façade conserve le domaine du service natif autonome ; les MotionPlans
multi-domaines et leurs contrôleurs restent les ports d'exécution communs.

Le retarget réutilise un éventuel callback de lissage retenu. Java protège les
handles tracker/trajectoire contre leur fermeture réentrante et conserve la cause
d'une exception du callback. Un échec conserve l'ancienne courbe ; une tentative
suivante peut réussir. Ce service n'atteste ni contact physique ni accessibilité
d'une nouvelle topologie : `REPLAN_REQUIRED` doit être traité par l'application.
