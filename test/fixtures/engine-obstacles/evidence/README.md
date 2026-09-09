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

Depuis la racine, activer une fois le rendu automatique (Python 3 avec matplotlib
et numpy ; un environnement virtuel convient) :

```sh
python3 -m venv build/visual-venv
build/visual-venv/bin/python -m pip install -r tools/visualization/requirements.txt
cmake --preset native-dev -DBEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE=ON \
  -DPython3_EXECUTABLE="$PWD/build/visual-venv/bin/python"
cmake --build build/native-dev --target beyond-the-stars.visual-evidence --parallel 4
```

Cette dernière commande compile les tests, vérifie les 24 recherches et quatre
révisions d'obstacles, puis la progression des boucles Ground. Elle capture les
12 états et la boucle de référence, et rend quatre PNG dans
`build/native-dev/visual-evidence/Debug/`. Elle relance le calcul à chaque appel.
La quatrième planche, `motion-loop.png`, montre la courbe et la progression
mesurée du contrôleur : [protocole de suivi](../../motion-loop/evidence/README.md).
Sur Windows, utiliser le Python de `build/visual-venv/Scripts/` et passer
`--config Debug` à la compilation pour un générateur multiconfiguration.

L'option ajoute aussi le test CTest `beyond-the-stars.ground-obstacle-images`
(label `visual`) : après compilation, `ctest --test-dir build/native-dev -L visual
--output-on-failure` exécute la même chaîne. Le CTest natif sans images reste
disponible sans Python ni activation de l'option. Ground et les tests natifs sont
requis. Ne pas lancer la cible et le CTest simultanément dans le même répertoire.

La chaîne invalide ses anciens fichiers nommés, travaille dans un répertoire
temporaire et ne publie les captures/images qu'après succès du test et du rendu.
`complete.json`, écrit en dernier, identifie un lot complet. Les erreurs de test,
de dépendance ou de rendu font échouer la commande. `environment.json` conserve
la configuration et l'hôte du calcul pour le pied de page, même lors d'un rendu
ultérieur sur une autre machine. Les nombres de temps peuvent varier à chaque run.

Le job `full-and-sanitized` de `.github/workflows/native.yml` active ce CTest sur
les push/PR. Il archive les PNG, JSON et métadonnées pendant 14 jours, sous
`engine-obstacle-evidence-linux`, uniquement si `complete.json` existe. Le rendu
automatique ne compare pas les pixels à une image de référence et ne remplace pas
la relecture visuelle des axes/légendes. Les archives présentes dans Git ne sont
pas réécrites par les tests.

Pour reproduire les images archivées sans relancer les chronomètres :

```sh
build/visual-venv/bin/python tools/visualization/render_obstacle_evidence.py test/fixtures/engine-obstacles/evidence build/obstacle-images
```

Le renderer accepte JSON brut ou gzip, vérifie que les routes/corridors correspondent
aux états libre/bloqué, et nécessite matplotlib et numpy. Les images ont été relues
visuellement après correction des espacements d'axes et de métriques.

Validation : 76/76 tests natifs hors corpus Ground en 19,54 s
(`build/obstacle-visual-native.log`), clang-tidy propre sur l'exporteur
(`build/obstacle-visual-tidy-final.log`). Le rendu depuis les archives gzip a été
exécuté ; aucune relance du moteur n'est nécessaire pour reproduire ces planches.

Validation de l'automatisation : cible CMake complète réussie, 80/80 CTests natifs
en 418,40 s (corpus Recast externe inclus ; génération des images en 7,75 s).
Les trois nouvelles sorties ont été relues. Les contrôles de processus natif
en échec et de dépendances de rendu absentes ne laissent aucune preuve périmée
et préservent un fichier tiers dans le dossier de sortie. Une route incohérente
est rejetée même avec `python -O`. Les configurations sans Ground ou sans les
modules Python requis sont refusées explicitement. Journaux :
`build/visual-automation-{target,native,failures}.log`. Le workflow distant est
configuré mais n'a pas été exécuté depuis ce commit local.
