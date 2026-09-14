# Navigation Studio

Éditeur de bureau C++20, Dear ImGui docking, ImGuizmo et Sokol : Direct3D 11 sous Windows,
OpenGL sous Linux et Metal sous macOS. Sources tierces épinglées, licences et SHA-256
dans `vendor/manifest.json`, sans téléchargement pendant la compilation.
Les headers Sokol sont conservés sans modification.

```sh
cmake --preset editor
cmake --build --preset editor --parallel 4
ctest --preset editor
# Linux (Windows : .exe ; générateur Visual Studio : sous-dossier Release)
build/Linux/editor/tools/editor/beyond-the-stars.editor
```

Linux requiert `libx11-dev libxi-dev libxcursor-dev libgl1-mesa-dev`.
Windows requiert un compilateur C++20 et le SDK Windows (MSVC ou LLVM-MinGW).
macOS requiert Xcode Command Line Tools. La matrice CI couvre ces trois systèmes ;
sa configuration ne prouve pas encore leur validation. Les essais locaux couvrent
Windows ARM64 et Linux ARM64/WSL.

## Utilisation

- **Navigation & régions** : onglet de navigation, calques sélectionnables et filtrage
  par acteur. Régions colore les polygones selon les véritables identifiants Recast ;
  saisir un ID pour isoler une région, `-1` pour toutes. Masquer Terrain ou activer
  Voir à travers pour inspecter les régions sous un plafond. Les IDs sont locaux au provider.
- **Éditeur de terrain** : onglet 3D complet avec caméra indépendante, palette et
  inspecteur. Blocs, dalles, murs, rampes, escaliers, échelles, colonnes et passerelles :
  choisir puis cliquer, ou glisser depuis la palette. Un aperçu montre la forme à placer.
  Sélection au clic ou dans la liste ; poignées **W** déplacement, **E** rotation,
  **R** dimensions ; axes locaux/globaux, grille et aimantation réglables.
  L'inspecteur conserve nom, transformation, segments et activation de chaque objet.
- **Ctrl+D** duplique, **Suppr** retire, **F** cadre la sélection ; **Ctrl+Z / Ctrl+Y**
  annulent/rétablissent l'édition. Une manipulation continue crée une seule étape.
  Générer remplace le terrain et ses objets ; Élever/Creuser sculpte la surface de base.
  Les échelles ont une géométrie éditable ; leur escalade physique n'est pas encore exécutée.
- Bouton droit : orbite ; bouton central : déplacement ; molette : zoom ; Cadrer :
  adapter la caméra aux bornes. Les trois axes conservent la même échelle.
- Outils Départ/Arrivée : placer les extrémités au clic, ou saisir leurs coordonnées.
  Ajouter crée un autre acteur ; rayon, vitesse, activité et trajectoires sont distincts.
- **Construire et calculer** : reconstruire après édition. Lecture/Pause, Pas et Reset
  pilotent le contrôleur natif et ORCA à 60 pas/s. Une sortie du support arrête toute
  la frame avant publication ; un reset est nécessaire. Un blocage de progression
  apparaît explicitement. Les durées affichées sont des mesures du processus courant.
- **Importer** ou déposer un fichier : OBJ Y-up, scénario du laboratoire JSON,
  scène sauvegardée JSON ou capture Minecraft `.btscase` versions 1 à 6. Le codec
  Minecraft et la conversion d'axes restent dans `platforms/minecraft/tools/editor`.
  Enregistrer écrit une scène autonome (surface, objets paramétriques, acteurs,
  politiques et calques). Le schéma 2 conserve les objets ; les scènes du schéma 1 restent lisibles.
  Les chemins relatifs partent du dossier depuis lequel le logiciel est lancé ;
  un chemin absolu ou le dépôt d'un fichier évite cette dépendance.

## Tests et images reproductibles

```sh
python tools/editor/verify_vendor.py
build/Linux/editor/tools/editor/beyond-the-stars.editor-tests \
  test/fixtures/recast-v1.6.0/dungeon.obj \
  tools/editor/tests/fixtures/codec-roundtrip.btscase build/editor-evidence
build/Linux/editor/tools/editor/beyond-the-stars.editor \
  build/editor-evidence/edited-terrain.json --view terrain --capture build/editor-evidence/terrain.ppm
build/Linux/editor/tools/editor/beyond-the-stars.editor \
  build/editor-evidence/avoidance-crossing.json --steps 1200 \
  --capture build/editor-evidence/avoidance.ppm
```

Sous Linux sans écran, préfixer les captures par `xvfb-run -a` (paquet `xvfb`).
`python tools/editor/capture_scenarios.py --build <dossier-exécutables> --output <dossier-preuves>`
automatise les contrats et cinq captures : terrain, objets, régions Recast, avoidance et Minecraft. La CI
Linux l'exécute sous Xvfb et conserve images, journaux et empreintes du binaire.
Le PPM provient du framebuffer natif, GUI et terrain compris ; aucune image de
substitution. Capture implémentée Windows/Linux, pas encore Metal. Le test Java
`tests/GenerateReplayCase.java` génère le fixture avec le vrai codec de production.

## Architecture et limites actuelles

`document` possède la scène ; `scene_object` les primitives et transformations ;
`scene_history` assemble la géométrie et possède annulation/rétablissement ;
`scene_io` la persistance ; `runner`
appelle les providers, MotionPlan, MovementController et LocalAvoidanceSystem natifs.
`panels` gère les commandes et `object_panel` la palette/inspection ; `viewport`
partage les mêmes matrices entre rendu, sélection et ImGuizmo ; `render_target` isole le framebuffer. Le terrain
procédural et les solides réutilisent `test/lab`, le lecteur OBJ est partagé dans
`tools/scene`. Aucun algorithme de navigation n'est réimplémenté dans l'interface.

Ground monolithique et Volume sont disponibles. Le streaming des chunks, le détail
hiérarchique complet, la physique Jolt/actions, l'inspection temporelle des anciennes
télémétries et les builds asynchrones restent à raccorder. Importer un scénario du
laboratoire importe sa géométrie et son acteur ; son obstacle mobile et son exécution
physique ne sont pas rejoués. Un croisement ORCA parfaitement symétrique peut rester
bloqué : le test conserve ce résultat, sans prétendre que les acteurs arrivent.
Budgets : 2 millions de triangles, 4 096 objets, 128 acteurs importés, 8 annulations sous budget
géométrique, 200 000 primitives par vue, 10 000 positions de trace par acteur.
Les captures de validation et limitations sont suivies par `EDIT-001`.

Le preset `editor-lint` active les mêmes règles Clang-tidy strictes que le moteur :
`cmake --preset editor-lint`, puis `cmake --build build/<OS>/editor-lint --target beyond-the-stars.editor beyond-the-stars.editor-tests`.

Voir [l'audit des outils remplacés](TOOL_AUDIT.md).
Preuves du lot : [tests et images Windows/Linux](../../test/benchmarks/reports/editor-20260914/README.md).
