# Ground — peinture et sweep partagés

Lot du 10 septembre 2026, base `ed82e538`. Les deux implémentations de
`paintRectRegion` sont réunies dans le propriétaire privé des régions Ground.
Watershed, monotone et layers appellent ce même code. Le parcours commun des
deux partitions par sweep devient `buildSweptRegions` ; leurs fonctions publiques
gardent leurs signatures et sélectionnent leur filtre final distinct.

Les ordres de peinture des coins, de parcours et de réattribution des IDs restent
identiques. Scratch, chemins d'échec, libérations et publication finale restent
dans le même appel. Les filtres d'adjacence des régions monotones et de recouvrement
vertical des layers ne sont pas fusionnés. Aucune tolérance, politique de filtre
ou règle propre à un jeu n'est ajoutée.

## Comparaison sur les maillages externes

Le nouveau test `ground_region_tests.cpp` utilise l'importeur OBJ déjà présent,
déplacé dans `ground_corpus_mesh.h` et partagé avec les tests de corridors. Les
octets des trois maillages Recast v1.6.0 restent vérifiés par le manifeste CMake.
La conversion vers le kernel restaure Y-up et l'ordre des sommets d'origine.

Les captures ont été prises avec ce même harness **avant de modifier les kernels**,
puis après recompilation. Chaque cas capture tous les IDs des spans, leur nombre
et le maximum de régions publié. Les fichiers ont été comparés octet par octet ;
leurs tailles et SHA-256 sont conservés dans [validation.json](validation.json).

| Maillage | Cas | Spans comparés | Différences |
|---|---:|---:|---:|
| dungeon | 18 | 423 252 | 0 |
| nav_test | 18 | 1 022 310 | 0 |
| undulating | 18 | 1 901 106 | 0 |
| Total | 54 | 3 346 668 | 0 |

Matrice par maillage : trois partitions (watershed, monotone, layers), bordures
de 0/1/3 cellules, filtrage désactivé ou paramètres `minRegionArea=64` /
`mergeRegionArea=400`. Layers ne consomme pas le paramètre de fusion. Cellules
de 0,3 m, hauteur de voxel 0,2 m, agent de 10 voxels de haut, montée de 4 et
érosion de 2. Le nombre de spans inclut leur réexamen dans les différentes variantes.

Les trois tests permanents vérifient aussi que la partition conserve hauteurs,
connexions et aires, que les spans nuls restent sans région, que les flags de
bordure correspondent à la position et que des régions intérieures subsistent.
Le test de contours existant injecte quatre refus supplémentaires : première ou
seconde allocation de scratch, dans les deux partitions par sweep. Aucun buffer
ne fuit et les anciens IDs, `maxRegions` et `borderSize` restent inchangés. Cela
ne couvre pas tous les points d'allocation des filtres finaux.

## Non-régression et duplication

| Contrôle | Résultat |
|---|---|
| Build strict Windows ARM64 Release | Réussi |
| Suite native élargie, six tests de corpus | 83/83, zéro ignoré, 20,94 s |
| Contrats historiques, seuils inchangés, séquentiels | 21/21, 9,62 s |
| Intégrations Minecraft / architecture | 17 navigation + 14 replay passent |
| Images CTest | Quatre régénérées, vue obstacle 3D examinée |
| jscpd historique, 12 lignes / 100 tokens | Zéro groupe, configuration inchangée |
| CPD exact C/C++ de production, 100 tokens | 24 → 22 groupes |
| Corps exacts C/C++ de production, au moins 30 tokens | 11 → 10 groupes |
| CPD exact dans les tests C/C++ | 9 → 9 groupes, importeur partagé |
| Clang-tidy global | 266 fichiers, 249 propres, 17 en échec ; les mêmes 94 diagnostics uniques |
| Format / marqueurs explicites de dette | 507 / 790 fichiers, contrôles réussis |

Le nouveau fichier de test voit les diagnostics préexistants du header Ground,
sans diagnostic propre ajouté. Les sources de kernels restent hors du runner
Clang-tidy first-party existant ; elles restent incluses dans CPD et Tree-sitter.
L'inventaire élargi compte 913 fichiers / 4 914 corps et conserve les 88 fichiers
signalés avec des erreurs de parse. [Occurrences de production restantes](duplication.json).
Le zéro global de duplication n'est toujours pas établi.

Le benchmark streaming conserve 250 000 triangles, 128 tuiles, zéro tuile
reconstruite à chaud et une après édition. Les 32 requêtes prennent 213,670 ms,
avec 1 140 points et checksum 38 496. Aucun gain CPU n'est déduit de ce passage
isolé. Les images ont été générées pendant les tests concurrents ; leurs durées
d'opérations ne constituent pas une mesure de performance isolée.

Les images locales sont dans `build/Windows/ground-regions-visual-review/`.
Les outils d'audit ont tourné sous WSL ; la suite native Linux n'a pas été
rejouée. Les intégrations Minecraft utilisent des observations simulées.

## Rejouer

Après configuration et compilation du build natif avec Ground :

```sh
ctest --test-dir build/Windows/native-dev -R 'ground-regions\.|ground-contours' --output-on-failure
ctest --test-dir build/Windows/native-dev -E benchmark-contract --output-on-failure --parallel 4
ctest --test-dir build/Windows/native-dev -R benchmark-contract --output-on-failure --parallel 1
```

L'exécutable `native/tests/beyond-the-stars.ground-regions` (suffixe `.exe` sous
Windows) accepte le chemin OBJ puis un chemin de capture optionnel. Les trois
captures du lot se trouvent dans `build/ground-regions-{before,after}/`.
Les [détecteurs de duplication](../../../../tools/lint/DUPLICATION.md) sont rejouables
avec les mêmes versions et seuils que l'audit initial.
