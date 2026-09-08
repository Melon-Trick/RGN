# Preuves visuelles Ground — 8 septembre 2026

Ces images proviennent des valeurs natives exportées par les tests. Elles montrent
les triangles de la géométrie source, les polygones du navmesh streamé (recouvrements
de bordure inclus), les cellules et triangles détaillés des corridors retenus, les
chemins et les endpoints d'action. Les corridors utilisent exclusivement les snapshots
`Path::topology` du résultat, pas les flags mutables `corridor` du debug.
Le navmesh gris est la géométrie publiée du debug ; aucun de ses flags de requête
ne sert à identifier un corridor. Les axes XY sont translatés pour rester lisibles.

| Capture | Origine | Résultat représenté |
|---|---|---|
| [Terrain ondulé](undulating.png) · [données](undulating.json.gz) | `undulating.obj` intact, Recast v1.6.0, 5 202 triangles | seed 42, paire 0, links activés, après raffinement, avant édition |
| [Trou à la couture](seam-gap.png) · [données](seam-gap.json.gz) | fixture synthétique permanent `ground-streaming-actions`, 2 208 triangles | trou de 2 m, une action, axe X, coordonnées positives, sens aller, avant édition |
| [Marche à la couture](seam-step.png) · [données](seam-step.json.gz) | même test synthétique, 2 304 triangles | marche de 1 m, une action, axe X, coordonnées positives, sens aller, avant édition |

Les deux fixtures synthétiques ne sont pas des scènes Recast amont. Les fichiers
OBJ, la licence et le manifest amont restent intacts. Les JSON gzip conservent les
valeurs float avec leur précision de round-trip ainsi que les sources/références des
actions et cellules. Ces identités sont locales à l'exécution ; les métadonnées restent dans les données
et ce document, pour conserver des images lisibles.

Orange : monolithique. Bleu : streaming. Les surfaces colorées représentent les
cellules complètes sélectionnées ; leur largeur n'est pas celle du corps de l'agent.
Rose pointillé : discontinuité explicite entre endpoints. Cette corde ne représente
ni une marche ni une trajectoire balistique simulée. La vue 3D superpose les chemins
pour les rendre visibles ; elle n'est pas un test d'occlusion ou de collision.
Ces images ne certifient ni le gabarit sur toute la route ni l'exécution Minecraft.

## Reproduire

Depuis la racine du dépôt après compilation native :

```sh
build/native-dev/native/tests/beyond-the-stars.ground-streaming-actions build/seam
build/native-dev/native/tests/beyond-the-stars.ground-corpus \
  test/fixtures/recast-v1.6.0/undulating.obj 1 links 42 build/undulating
```

Le premier test exporte les deux sens, avant/après édition, pour le trou et la marche
non tournés en coordonnées positives. Les 64 comparaisons restent toutes exécutées.
Le second exporte la paire 0 dans chaque phase ; utiliser 64 paires pour l'audit
complet. Le prefix doit désigner un répertoire existant et sert seulement au diagnostic.

Le renderer requiert Python, matplotlib et numpy. Il accepte les JSON bruts ou gzip :

```sh
python tools/visualization/render_ground_evidence.py \
  test/fixtures/recast-v1.6.0/evidence/undulating.json.gz build/undulating.png \
  --title "Terrain Recast externe · maillage et corridors"
```

Rendu conservé : Python 3.12 ARM64 Windows, matplotlib 3.11.1, numpy 2.5.3, backend
Agg, 2 560 × 1 760 pixels. Les captures viennent de la bibliothèque native Debug
GCC 13.3 sous Ubuntu 24.04 WSL2 ARM64. Les [résultats et limites du lot](../ACTION_VALIDATION.md)
complètent l'inspection visuelle.

## Échelles et mesures affichées

La projection est orthographique, avec un facteur vertical **fixe ×4** pour toutes
les scènes. Le rapport de boîte vaut `(étendue X, étendue Y, 4 × étendue Z)` après
marges en unités du monde. Les coordonnées, le relief et les graduations restent
en mètres natifs ; seules les dimensions visuelles sont amplifiées. Les marges
incluent aussi les hauteurs quantifiées du navmesh et du chemin, sans normaliser
chaque relief vers une hauteur arbitraire. Une mise à l'échelle uniforme des données
conserve donc les proportions affichées. Les triangles fins montrent la géométrie
source ; les contours gris plus foncés montrent le navmesh.

`timings_ms` contient des temps écoulés de `std::chrono::steady_clock` autour des
appels natifs : construction du provider monolithique ; synchronisation streaming
jusqu'au retour de `waitForRefinement` ; puis chaque `findPath`. L'export du debug,
la sérialisation, MotionPlan et le rendu Python sont hors chronométrage. Ce sont des
mesures uniques en Debug WSL ARM64, sans percentile ni seuil de performance.
Le coût streaming comprend sa recherche multi-tuiles ; aucun débit extrapolé n'est
affiché. Les captures montrées sont avant édition ; les deux fixtures ont également
vérifié une synchronisation inchangée avant la recherche.

Rejeu instrumenté : 64 comparaisons des fixtures et quatre comparaisons sur le
terrain externe intact, seed 42, avant/après édition. Aucun parcours perdu,
malformé, origine non supportée ou erreur de recherche sur ce rejeu. Les journaux
locaux sont `build/visual-timed-{seam,undulating}.log`. Cela complète l'audit externe
plus large conservé dans `ACTION_VALIDATION.md`, sans remplacer ses différences
encore ouvertes. La longueur, le nombre de points, de cellules du corridor et
les actions sont lus directement dans le résultat natif associé au chronométrage.
