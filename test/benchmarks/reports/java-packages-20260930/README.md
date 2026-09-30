# Java internal : propriétaires et frontières

30 septembre 2026, Windows ARM64, JDK 25. Base `1fa1a14e`.

69 classes déplacées vers leurs propriétaires ; aucune classe de production à la
racine de `internal`. 50 packages déclarés avec dépendances autorisées acycliques.
Les packages techniques refusent les dépendances métier ; aucun package interne
n'est exporté par JPMS. Les ports interpackages nécessaires sont explicitement publics
à l'intérieur du module, sans élargissement de l'API Java exportée.

65 corps sur 69 sont identiques après normalisation des imports, packages,
espaces et visibilité `public`. Les quatre exceptions sont la consolidation du
codec `VoxelCoordinate` dans `NativeGeometry` et ses consommateurs
`NativeVolumeView`, `NativeQueryServices`, `NativeQueryObserver` : même layout,
mêmes offsets, plus de dépendance des callbacks vers la vue concrète.

Validation : 10 tests du garde, six contrôles CTest, contrats Java, toute la suite
FFM, Spotless, Javadoc et publication Maven locale réussis en **24,72 s**.
Le premier passage refusé par Spotless après modification des fins de ligne est
conservé avec le passage final dans [validation.zip](validation.zip).
Les logs de compilation, le manifeste des déplacements et la comparaison des
corps sont conservés dans cette archive vérifiée SHA-256.

Cette tranche valide les frontières Java, pas les performances de navigation ni
la refonte entière. `NativeFunctions` reste à découper par responsabilité ;
kernel natif, Studio et audit transversal restent ouverts sous ARCH-001.
