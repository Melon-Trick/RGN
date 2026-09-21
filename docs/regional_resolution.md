# Résolution régionale — ABI 1.54

`NavigationResolutionSystem` et `NavigationResolution` construisent le même monde
natif : chaque région choisit sa résolution, son padding et ses budgets. Les
requêtes utilisent le contrat commun et ses politiques retenues ; les volumes
publiés sont exposés par le `NavigationProvider` immuable existant.

```java
var fine = ResolutionRegion.configure("port", portBounds,
    v -> v.voxelSize(0.5F).obstaclePadding(0.2F));
var coarse = ResolutionRegion.configure("montagne", mountainBounds,
    v -> v.voxelSize(1.0F).maximumVoxels(1_000_000));
try (var world = sdk.resolution()) {
    var outcome = world.rebuild(mesh, List.of(fine, coarse),
        s -> s.maximumRegions(8).maximumConnectionGap(0.001F).rejectOverlaps(true));
    if (outcome.succeeded()) {
        try (var path = world.findPath(start, goal);
             var region = world.provider(0)) {
            float cell = region.readVolume(view -> view.voxelSize());
        }
    }
}
```

C++ : `resolutionRegion(name, bounds, callback)` réutilise
`NavigationVolumeSetup` ; `resolutionSettings(callback)` configure le runtime.
Il n'y a pas d'étape terminale de builder. C conserve des structures versionnées
pour réglages, régions, résultat et métadonnées.

Le résultat distingue succès, région invalide, chevauchement, budget de régions
et échec de construction. Un refus ne publie pas de monde partiel. Le compteur
`builtRegions` conserve la sémantique native de progression diagnostique, pas un
nombre de régions déjà publiées. Une erreur du protocole C lève `NativeException`
en Java ; un refus de construction est un `ResolutionBuildResult`.

Les noms sont copiés en UTF-8 avec longueur explicite, sans troncature et avec
conservation des NUL internes. L'ordre des régions est celui de la publication.
Les providers conservent leur génération après reconstruction, `clear` et
fermeture. `providerAt` cherche dans les bornes navigables du volume natif,
qui peuvent être arrondies à une grille cubique.

Sérialiser les lectures composées avec les mutations. Le port refuse la réentrée
sur un propriétaire occupé, conserve son runtime pendant les callbacks de requête
et interdit la fermeture Java pendant cet emprunt. Les callbacks ne sont pas
sérialisés dans les paramètres du monde.

## Configuration Volume complète

`VolumeConfig` et `NavigationVolumeSetup` exposent désormais `obstaclePadding`,
comme C++. `VolumeConfig.configure(bounds, callback)` partage le builder avec
Engine et résolution. Une limite de champ de distance nulle désactive la
propagation anticipée pour un volume ordinaire ; le runtime de résolution garde
sa validation native exigeant une limite non nulle. La physique d'un agent reste
indépendante de cette dilatation géométrique.

L'ABI ajoute `obstacle_padding` à l'offset **64**, après la structure historique
entière (64 octets). Les anciens 60–64 octets de paramètres restent acceptés ;
leur padding indéterminé à 60 n'est jamais interprété comme un champ. Les
nouveaux clients utilisent 72 octets, avec le mot réservé à 60 nul. L'ancien
constructeur Java à cinq paramètres est conservé et utilise le padding par défaut.
Les décodeurs natifs de création Volume, Engine et résolution sont partagés.

Neuf fonctions sont ajoutées à la table ABI, offsets 2104–2168 en 64 bits,
taille totale 2176. Les enregistrements plugin 1.4 et leurs préfixes restent
inchangés. Les modes de recherche et les paramètres par défaut ne changent pas.

[Preuves](../test/benchmarks/reports/regional-resolution-20260918/README.md).
