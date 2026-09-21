# Occlusion autonome — ABI 1.56

`NavigationDynamicOcclusion` possède temporairement un ensemble de cellules
occupées. C/Java utilisent ce même propriétaire natif : aucun rasteriseur ni
compteur de chevauchement n'est recopié. L'Engine garde son propre cycle de vie
pour les obstacles qu'il observe ; le propriétaire autonome reste utilisable
sans Engine et conserve son Volume après fermeture de la façade source.

```java
try (var budget = sdk.retainedMemoryBudget(1 << 20);
     var obstacle = volume.occlusion(budget)) {
    obstacle.updateShape(
        NavigationShape.orientedBox(new Vec3(.5F, 2, 1), Vec3.FORWARD, Vec3.UP),
        NavigationTransform.at(new Vec3(8, 4, 1)).forward(new Vec3(0, 1, 0)),
        100_000);
    // Requêtes et inspections du Volume reflètent cette publication.
    obstacle.clear();
}
```

`update(List<VoxelCoordinate>)` remplace les cellules de ce seul propriétaire ;
les doublons sont fusionnés. `updateShape` accepte sphère, capsule et boîte
orientée, une transformation rigide et une limite explicite de cellules testées.
Le placement doit avoir des axes orthonormaux ; l'échelle et le cisaillement ne
font pas partie de ce contrat. Les formes, axes et transports sont partagés avec
l'avoidance et les modèles de mouvement.

`info()` expose Volume et nombre de cellules ; `voxels()` copie l'ensemble, sans
ordre garanti. Les propriétaires sont sérialisés par l'admission native ; le
client doit aussi sérialiser ses lectures composées et sa fermeture. Java suit
les contrôles communs de bibliothèque et de durée de vie.

Un retrait ne libère une cellule que lorsque son dernier propriétaire dynamique
la quitte ; la géométrie statique reste intacte. Les captures antérieures gardent
leur occupation. Un refus de mise à jour conserve l'ancien ensemble. Les
arguments invalides donnent `INVALID_ARGUMENT`, un refus natif de publication ou
de rasterisation `NOT_READY`, un refus d'allocation `OUT_OF_MEMORY`.

`clear()` confirme le retrait immédiat ou conserve la propriété pour une nouvelle
tentative. À la destruction, si l'allocation nécessaire au retrait échoue, le
mécanisme natif transfère son enregistrement de retrait au Volume. La prochaine
lecture de l'état le réessaie ; la destruction n'invente pas une publication
réussie. Les contrats historiques d'allocation et de retrait différé restent actifs.

Le ledger `RetainedMemoryBudget` peut être partagé entre plusieurs occlusions.
Son état suit les allocations après fermeture de la façade. Ses compteurs mesurent
les propriétaires et cellules admis, **pas** le RSS ni tout le scratch des
publications Volume. Le port ne remplace pas le budget global Engine et ne ferme
pas PUB-001. `volume.occlusion()` crée le même propriétaire sans ledger.

Les conversions primitives et transformations sont communes aux consommateurs
existants. La table C conserve les préfixes historiques et expose 294 fonctions ;
la garde de parité contrôle 17 familles, dont ces géométries.
[Preuves](../test/benchmarks/reports/occlusion-api-20260921/README.md).
