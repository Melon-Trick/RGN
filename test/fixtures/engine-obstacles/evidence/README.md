# Preuves visuelles des obstacles Engine — 9 septembre 2026

| Planche | Vérification |
|---|---|
| [Cycle de l'obstacle](obstacle-cycle.png) | insertion, synchronisation inchangée, refus de budget, déplacement hors région, retrait |
| [Marge à la frontière](obstacle-margin.png) | même cycle, avec une boîte brute extérieure dont la marge coupe la voie |
| [Comparaison 3D](obstacle-3d.png) | géométrie brute, marge, maillage publié et corridor après retrait |

Deux fixtures synthétiques permanents de `ground_obstacle_visual_tests.cpp`,
distincts du corpus Recast externe. Le CTest `beyond-the-stars.ground-obstacle-visual`
vérifie 24 recherches directionnelles sur 12 états et quatre conservations de
révision (synchronisation inchangée et budget refusé). Un échec de recherche exporte
un chemin vide, même si l'agent conserve une ancienne route. Le corridor provient
du `Path::topology` retenu par le résultat courant ; aucun flag mutable du debug
n'est utilisé. Le maillage vient de `captureGroundDebug` sur cette génération.

Les captures `wall-0` à `wall-5` et `margin-0` à `margin-5` conservent triangles,
polygones, cellules de corridor, chemin et temps natifs. Les deux manifests
`wall.json.gz` et `margin.json.gz` contiennent les bornes observées, la marge,
les endpoints, les révisions et les fichiers associés. Les coordonnées sont en
mètres natifs. La grille à un mètre sert de repère, pas de maillage de navigation.
Les boîtes orange représentent l'élargissement isotrope configuré (0,1 m ou 4 m).
Les polygones projetés peuvent se superposer en vue de dessus : la présence d'un
polygone sur le dessus d'une boîte n'implique pas une connexion praticable au sol.

« Opération » mesure l'appel Engine de la phase jusqu'à la fin de sa maintenance :
construction initiale, observation, synchronisation, refus, déplacement ou retrait.
« Requête » mesure l'appel aller `Engine::navigate`, incluant recherche et préparation
de route/Motion. Export, capture du debug et rendu sont hors chronométrage. Il s'agit
d'une mesure par opération, Debug GCC sous WSL Ubuntu ARM64, sans gain de performance
ni percentile revendiqué. La recherche retour est vérifiée mais non affichée.

Les vues 3D utilisent une projection orthographique, la même caméra et les mêmes
bornes entre panneaux. L'amplification verticale reste fixe à ×4 ; les graduations
restent en mètres. Les couleurs transparentes permettent de voir le maillage sous
les boîtes. Ce sont des preuves de l'état du moteur et du résultat de recherche,
pas une simulation ou une certification physique Minecraft.

## Reproduire

Depuis la racine, après compilation native :

```sh
mkdir -p build/obstacle-visual
build/native-dev/native/tests/beyond-the-stars.ground-obstacle-visual build/obstacle-visual
python tools/visualization/render_obstacle_evidence.py build/obstacle-visual build/obstacle-images
```

Pour reproduire les images archivées sans relancer les chronomètres :

```sh
python tools/visualization/render_obstacle_evidence.py test/fixtures/engine-obstacles/evidence build/obstacle-images
```

Le renderer accepte JSON brut ou gzip, vérifie que les routes/corridors correspondent
aux états libre/bloqué, et nécessite matplotlib et numpy. Les images ont été relues
visuellement après correction des espacements d'axes et de métriques.

Validation : 76/76 tests natifs hors corpus Ground en 19,54 s
(`build/obstacle-visual-native.log`), clang-tidy propre sur l'exporteur
(`build/obstacle-visual-tidy-final.log`). Le rendu depuis les archives gzip a été
exécuté ; aucune relance du moteur n'est nécessaire pour reproduire ces planches.
