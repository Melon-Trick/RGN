# Volumes immuables — ABI 1.53

`NavigationVolume.captureProvider()` capture les données natives sans donner de
mutateur. Le `NavigationProvider` obtenu utilise le contrat de requête commun et
peut être enregistré dans un Engine. Il reste utilisable après édition ou
fermeture du volume source. Chaque capture conserve sa génération.

```java
try (var provider = volume.captureProvider()) {
    long revision = provider.readVolume(view -> view.revision());
    try (var path = provider.findPath(start, goal)) {
        // Résultat autonome ; les requêtes utilisent la génération capturée.
    }
}
```

`readVolume` donne le même `VolumeQueryView` que les callbacks de plugins : bornes,
dimensions, résolution, révision, appartenance, occupation, dégagement et centre.
La vue est empruntée uniquement pendant le callback, sur son thread. Elle ne
peut pas s'échapper ; fermer le provider pendant cette lecture est refusé.
Un provider Surface renvoie `NOT_SUPPORTED`, sans prétendre fournir une grille.

C : `rgn_navigation_volume_capture_provider` retourne un provider propriétaire ;
`rgn_navigation_provider_volume_view` remplit un `RgnPluginVolumeView` initialisé
avec sa taille et `RGN_PLUGIN_STRUCT_VERSION_1`. Le contexte et ses callbacks
restent valides jusqu'à la destruction du provider. Le client C respecte cette
durée de vie. C++ conserve `Volume::immutableSnapshot()` et
`VolumeNavigationProvider`, sans ajouter une nouvelle abstraction concurrente.
L'adaptateur du plugin et celui du binding partagent la même fabrique de vue.

Les deux fonctions sont ajoutées à la table ABI aux offsets 2088 et 2096
(64 bits, taille 2104). Aucun enregistrement de plugin ni préfixe existant ne
change. La capture ne certifie pas les contacts physiques.

[Validation](../test/benchmarks/reports/immutable-provider-20260918/README.md).
