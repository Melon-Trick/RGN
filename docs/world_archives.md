# Archives et préparation des chunks

L’ABI 1.50 expose les codecs `NavigationChunk` et `NavigationWorldArchive`
existants, leurs limites, frontières, deltas, préparation et installation
dans le streaming. Java utilise ces mêmes algorithmes. Les coordonnées
occupées emploient le codec partagé avec les mises à jour de Volume.

```java
try (var archive = sdk.worldArchive()) {
    var stats = archive.prepare(records, config -> config
        .workerCount(4)
        .maximumBoundaryVoxelsPerChunk(100_000)
        .maximumNeighboursPerVoxel(3));
    archive.addDelta(new WorldDelta(sequence, chunkId, bounds, occupied));
    var changes = archive.applyDeltas();
    archive.writeTo(outputStream);
    archive.install(streaming);
}
```

`sdk.readWorldArchive(bytes, limits)` et `sdk.readChunk(bytes, limits)`
acceptent aussi un `InputStream`. Les méthodes de flux ne ferment ni ne
flushent les streams de l’hôte ; les erreurs `IOException` sont propagées.
`ChunkLimits.configure`, `WorldArchiveLimits.configure` et
`ChunkBuildConfig.configure` fournissent la configuration fluide, sans
appel terminal `build`. C++ propose `chunkLimits`, `worldArchiveLimits`
et `chunkBuildSettings`, avec les mêmes champs et valeurs par défaut.

## Contrats

- Un chunk retient ses Volumes. Ses frontières contiennent code spatial,
  index de Volume, couche, faces, navigabilité et adjacences complètes.
  `volume(index)` et `archive.chunk(index).data()` rendent des propriétaires
  indépendants à fermer ; ils partagent les données natives. Sérialiser
  l’accès aux données mutables, y compris via des handles différents.
- `prepare` initialise une archive vide ; `rebuild` remplace des identités
  existantes. La préparation native travaille sur des copies et ne publie
  pas de génération partielle en cas de refus.
- Les deltas sont appliqués dans l’ordre de leur séquence. Ils restent
  enregistrés pour sérialisation et rejeu ; appliquer n’efface pas la liste.
  Cette opération ne promet pas une transaction globale entre tous les chunks.
- L’installation utilise les loaders natifs retenus. Fermer l’archive
  n’invalide pas les données installées dans le streaming.
- Les callbacks de flux C sont synchrones et empruntés. Le propriétaire
  natif reste vivant pendant l’appel ; les opérations réentrantes sur ce
  propriétaire sont refusées. Java refuse également sa fermeture réentrante.
- Les getters C à buffer compté acceptent `NULL, 0` pour lire les métadonnées.
  Un buffer de capacité insuffisante ne reçoit pas de résultat partiel.

## Format et ressources

Le format de monde écrit `RGNWLD01` avec son checksum et ses lecteurs historiques.
Les signatures antérieures restent acceptées en lecture ; voir la
[migration d'identité](product_identity.md).
Les limites natives vérifient taille d’archive, nombres de chunks/deltas,
frontières, adjacences et voxels. Le descripteur C de lecture peut emprunter
un buffer contigu ou utiliser un callback, exclusivement. Les lectures
partielles sont assemblées sans consommer les octets d’une archive suivante.

L’écriture regroupe les callbacks dans un tampon de 64 Kio alloué sur le tas.
Le codec natif de monde matérialise aussi son payload pour le checksum :
ce port ne promet pas une consommation mémoire constante pour toute l’archive.
La variante Java `byte[]` copie les octets vers une arène native pour éviter
un callback par champ ; `toBytes()` matérialise le résultat en mémoire Java.

Les chunks restent volumiques. Ce port ne crée pas de sérialisation Surface,
de routage grossier C/Java ni d’exécuteur physique dans le runner.

[Validation Windows ARM64](../test/benchmarks/reports/world-archives-20260917/README.md).
