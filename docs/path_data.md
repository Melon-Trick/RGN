# Données complètes de chemin

L'ABI 1.48 permet de construire et de capturer tous les champs du `Path` C++.
`bts_navigation_path_create_data` copie une description `BtsNavigationPathData`.
`bts_navigation_path_capture_data` fournit une copie possédée dont les buffers
restent valides jusqu'à `bts_navigation_path_data_destroy`, même après destruction
du chemin source. Initialiser `struct_size` et `struct_version` avant capture.
Les lecteurs historiques restent disponibles pour les lectures légères.

En Java, `path.data()` retourne un `PathData` immutable et indépendant du handle.
`sdk.createPath(data)` restaure cette valeur ; `sdk.createPath(setup -> ...)`
permet une configuration fluide sans appel terminal `build()`. Les listes sont
copiées et chaque propriété dispose de son champ typé :

- points : position, voxel/volume, direction, orientation, dégagement, courbure,
  vitesse recommandée et repère ;
- échantillons de dégagement, révisions des volumes et repères avec transformées ;
- portails avec coût/payload et occurrence sur le chemin ;
- statistiques de recherche, hiérarchie et post-traitement ;
- snapshots de topologie complets, sélections de cellules et plages de points ;
- discontinuités avec source, référence et endpoints adjacents.

Les sélections partageant le même snapshot conservent ce partage, dans la capture
C, dans la valeur Java et dans le chemin restauré. Les indices de triangles et
de cellules restent ceux du snapshot complet. `cellCount == -1` en Java et
`UINT64_MAX` en C sélectionnent les cellules restantes. Une couche hiérarchique
absente est représentée par `-1` / `UINT32_MAX`.

La création refuse les comptes débordants, buffers absents, indices invalides,
coordonnées non finies, coûts négatifs et booléens inconnus. Les dégagements
peuvent être infinis. Les compteurs sont conservés, sans recalcul des métriques.
Cette validation vérifie la structure des données, pas la sécurité physique du
trajet. Le résultat de requête et les oracles physiques ne sont pas des champs
de `Path` et restent portés par leurs contrats existants.

Coût : O(points + échantillons + métadonnées + géométrie des snapshots uniques),
en temps et stockage supplémentaire. Éviter une capture complète à chaque frame
si seuls les points ou une page de corridor sont nécessaires. Les captures C
peuvent être lues concurremment ; leur destruction doit attendre les lecteurs.

[Preuves Windows ARM64](../test/benchmarks/reports/path-data-20260917/README.md).
