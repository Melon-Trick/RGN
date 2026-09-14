# Navigation Studio

Éditeur de bureau C++20, Dear ImGui docking et Sokol : Direct3D 11 sous Windows,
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

- **Vue 3D** : navigation et calques sélectionnables, filtrage par acteur.
- **Édition terrain** : surface et triangulation, caméra indépendante. Générer un
  terrain, choisir Élever/Creuser et cliquer pour sculpter ; Bloc ajoute un solide
  de la taille choisie au point cliqué. Annuler restaure la géométrie et ses bornes.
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
  Enregistrer écrit une scène autonome (géométrie, acteurs, politiques et calques).

## Tests et images reproductibles

```sh
python tools/editor/verify_vendor.py
build/Linux/editor/tools/editor/beyond-the-stars.editor-tests \
  test/fixtures/recast-v1.6.0/dungeon.obj \
  tools/editor/tests/fixtures/codec-roundtrip.btscase build/editor-evidence
build/Linux/editor/tools/editor/beyond-the-stars.editor \
  build/editor-evidence/edited-terrain.json --capture build/editor-evidence/terrain.ppm
build/Linux/editor/tools/editor/beyond-the-stars.editor \
  build/editor-evidence/avoidance-crossing.json --steps 1200 \
  --capture build/editor-evidence/avoidance.ppm
```

Sous Linux sans écran, préfixer les captures par `xvfb-run -a` (paquet `xvfb`).
`python tools/editor/capture_scenarios.py --build <dossier-exécutables> --output <dossier-preuves>`
automatise les contrats et les trois captures terrain/avoidance/Minecraft. La CI
Linux l'exécute sous Xvfb et conserve images, journaux et empreintes du binaire.
Le PPM provient du framebuffer natif, GUI et terrain compris ; aucune image de
substitution. Capture implémentée Windows/Linux, pas encore Metal. Le test Java
`tests/GenerateReplayCase.java` génère le fixture avec le vrai codec de production.

## Architecture et limites actuelles

`document` possède les données et l'annulation ; `scene_io` la persistance ; `runner`
appelle les providers, MotionPlan, MovementController et LocalAvoidanceSystem natifs.
`panels` gère les commandes ; `viewport` et `render_target` le rendu. Le terrain
procédural et les solides réutilisent `test/lab`, le lecteur OBJ est partagé dans
`tools/scene`. Aucun algorithme de navigation n'est réimplémenté dans l'interface.

Ground monolithique et Volume sont disponibles. Le streaming des chunks, le détail
hiérarchique complet, la physique Jolt/actions, l'inspection temporelle des anciennes
télémétries et les builds asynchrones restent à raccorder. Importer un scénario du
laboratoire importe sa géométrie et son acteur ; son obstacle mobile et son exécution
physique ne sont pas rejoués. Un croisement ORCA parfaitement symétrique peut rester
bloqué : le test conserve ce résultat, sans prétendre que les acteurs arrivent.
Budgets : 2 millions de triangles, 128 acteurs importés, 8 annulations sous budget
géométrique, 200 000 primitives par vue, 10 000 positions de trace par acteur.
Les captures de validation et limitations sont suivies par `EDIT-001`.

Le preset `editor-lint` active les mêmes règles Clang-tidy strictes que le moteur :
`cmake --preset editor-lint`, puis `cmake --build build/<OS>/editor-lint --target beyond-the-stars.editor beyond-the-stars.editor-tests`.

Voir [l'audit des outils remplacés](TOOL_AUDIT.md).
Preuves du lot : [tests et images Windows/Linux](../../test/benchmarks/reports/editor-20260914/README.md).
