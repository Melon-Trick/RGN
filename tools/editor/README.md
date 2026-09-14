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

Linux requiert `libx11-dev libxi-dev libxcursor-dev libgl1-mesa-dev` et `zenity`
(ou KDialog) pour les dialogues de fichiers.
Windows requiert un compilateur C++20 et le SDK Windows (MSVC ou LLVM-MinGW).
macOS requiert Xcode Command Line Tools. La matrice CI couvre ces trois systèmes ;
sa configuration ne prouve pas encore leur validation. Les essais locaux couvrent
Windows ARM64 et Linux ARM64/WSL.

## Utilisation

Sans fichier en argument, le logiciel ouvre l'éditeur sur un terrain plat vide,
sans objet ni agent. Les exemples restent disponibles par import.

- **Navigation & régions** : onglet de navigation, calques sélectionnables et filtrage
  des trajets par acteur. **Trajets**, **Régions** et **Maillage** préparent des vues
  lisibles ; les diagnostics supplémentaires se déplient à la demande. La vue initiale
  affiche terrain, corps, chemin et corridor du seul agent sélectionné ; les autres
  agents restent visibles. Décocher le filtre pour comparer leurs trajets.
  Régions colore les triangles détaillés selon les véritables identifiants Recast ;
  saisir un ID pour isoler une région, `-1` pour toutes. Masquer Terrain ou activer
  Voir à travers pour inspecter les régions sous un plafond. Les IDs sont locaux au provider.
  Le remplissage suit le relief reconstruit et utilise des teintes atténuées avec éclairage.
  Le navmesh reste une approximation voxelisée : une pente refusée peut rester grise.
- **Éditeur de terrain** : onglet 3D complet avec caméra indépendante, palette et
  inspecteur. Blocs, dalles, murs, rampes, escaliers, échelles, colonnes et passerelles :
  choisir puis cliquer, ou glisser depuis la palette. Un aperçu montre la forme à placer.
  Sélection au clic ou dans la liste ; poignées **W** déplacement, **E** rotation,
  **R** dimensions ; axes locaux/globaux, grille et aimantation réglables.
  En mode rotation, régler le **Pas d'angle** ; la popup propose aussi **Tourner ±90 deg**.
  Glisser directement un objet conserve le point saisi et son altitude ; les poignées
  permettent aussi le déplacement vertical. **Clic droit** ouvre sa popup de propriétés :
  nom, transformation, segments, activation, duplication et suppression.
- **Ctrl+D** duplique, **Suppr** retire, **F** cadre la sélection ; **Ctrl+Z / Ctrl+Y**
  annulent/rétablissent l'édition. Une manipulation continue crée une seule étape.
  Générer remplace le terrain et ses objets. Relief avancé règle altitude, fréquence,
  octaves, persistance et graine ; Terrain plat prépare une surface sans bruit.
  Élever/Creuser/Aplanir/Lisser peignent la surface de base en maintenant le clic, avec aperçu,
  rayon, force et altitude cible. Chaque geste continu crée une seule annulation.
  Les échelles ont une géométrie éditable ; leur escalade physique n'est pas encore exécutée.
- Bouton droit : orbite ; bouton central : déplacement ; molette : zoom ; Cadrer :
  adapter la caméra aux bornes. Les trois axes conservent la même échelle.
- Dans **Éditeur de terrain**, **Placer un agent** puis cliquer le terrain. Glisser son
  corps pour déplacer son départ ; un clic simple ou droit ouvre sa popup de propriétés.
  Le glisser droit reste l'orbite. La popup règle capsule/boîte, rayon, hauteur, vitesse
  et activité. Ses actions ferment temporairement la popup pour placer départ, arrivée,
  centre ou points au clic. « Replacer dans la vue » modifie un point existant ;
  Terminer/Échap termine l'ajout de points et rouvre la popup. Départ/Arrivée
  se placent au clic ou par coordonnées ; les corps sont visibles avant construction.
  Cet onglet montre toujours la pose de départ éditable, même après une simulation.
  L'onglet Navigation affiche les positions simulées et permet seulement de sélectionner
  un agent : ses propriétés et son départ s'éditent dans l'éditeur de terrain.
- **Programmes** : Trajet simple rejoint l'arrivée une fois ; Aller-retour alterne
  départ et arrivée ; Patrouille suit les points puis revient en sens inverse ;
  Boucle suit les points puis rejoint le départ ; Cercle suit un anneau échantillonné
  (centre, rayon, sens et nombre de points réglables) ; Immobile reste sur place.
  Ajouter et réordonner les points dans l'inspecteur. Pause s'applique à chaque étape,
  Cycles limite les répétitions (`0` = sans fin). Une destination inaccessible arrête
  le programme avec un diagnostic. Reset reprend depuis le départ.
- Le calque **Programme** montre les objectifs demandés en pointillés violets ; **Chemins**
  affiche les routes natives calculées en cyan et **Traces** les déplacements exécutés en orange.
  **Corridors** remplit en vert translucide la surface détaillée des polygones retenus
  pour la route ; cette zone peut être large et ne représente pas le gabarit de l'agent.
  **Détail corridor**, dans les diagnostics, affiche ses triangles. **Navmesh** montre
  tous les triangles navigables. Départ trajet/Cible repèrent les extrémités du trajet
  sélectionné, avec des étiquettes superposées à la vue.
- **Construire et calculer** : reconstruire après édition. Lecture/Pause, Pas et Reset
  pilotent le contrôleur natif et ORCA à 60 pas/s. Une sortie du support arrête toute
  la frame avant publication ; un reset est nécessaire. Un blocage de progression
  apparaît explicitement. Les durées affichées sont des mesures du processus courant.
- **Importer** ouvre le navigateur de fichiers du système ; déposer un fichier fonctionne aussi : OBJ Y-up, scénario du laboratoire JSON,
  scène sauvegardée JSON ou capture Minecraft `.btscase` versions 1 à 6. Le codec
  Minecraft et la conversion d'axes restent dans `platforms/minecraft/tools/editor`.
  **Enregistrer** ouvre le dialogue du système pour choisir le fichier JSON, avec
  confirmation d'écrasement. Annuler laisse la scène et les fichiers intacts.
  L'emplacement proposé suit le chemin courant, initialement le dossier de lancement.
  La sauvegarde écrit une scène autonome (surface, objets paramétriques, acteurs,
  politiques et calques). Le schéma 2 conserve objets, corps et programmes ; les scènes
  anciennes sans ces champs restent lisibles, avec trajet simple et capsule par défaut.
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
automatise les contrats, les événements ImGui de clic/glissement et treize captures : démarrage vide, terrain, objets, régions Recast, relief sous trois vues, avoidance,
Minecraft, quatre agents, cercle et les deux popups de propriétés. `--inspect agent|object`
ouvre la popup de la sélection initiale pour reproduire ces captures. La CI
Linux l'exécute sous Xvfb et conserve images, journaux et empreintes du binaire.
Le PPM provient du framebuffer natif, GUI et terrain compris ; aucune image de
substitution. Capture implémentée Windows/Linux, pas encore Metal. Le test Java
`tests/GenerateReplayCase.java` génère le fixture avec le vrai codec de production.

## Architecture et limites actuelles

`document` possède la scène ; `scene_object` les primitives et transformations ;
`scene_history` assemble la géométrie et possède annulation/rétablissement ;
`scene_io` la persistance ; `behavior` décrit les objectifs ordonnés ; `runner_behavior`
recalcule chaque étape depuis la position courante, sans téléportation ; `runner`
appelle les providers, MotionPlan, MovementController et LocalAvoidanceSystem natifs.
`actor_body` partage dimensions, géométrie et forme native d'avoidance ;
`terrain_brush` partage l'application des quatre pinceaux et soude le lissage par
coordonnées communes. `scene_edit` possède le geste de déplacement testable sans interface ; `scene_input`
traduit les événements souris, `actor_panel` possède les popups et programmes.
`panels` gère les commandes et
`object_panel` la palette/inspection ; `viewport`
partage les mêmes matrices entre rendu, sélection et ImGuizmo ; `render_target` isole le framebuffer. Le terrain
procédural et les solides réutilisent `test/lab`, le lecteur OBJ est partagé dans
`tools/scene`. Aucun algorithme de navigation n'est réimplémenté dans l'interface.

Ground monolithique et Volume sont disponibles. Le streaming des chunks, le détail
hiérarchique complet, la physique Jolt/actions, l'inspection temporelle des anciennes
télémétries et les builds asynchrones restent à raccorder. Importer un scénario du
laboratoire importe sa géométrie et son acteur ; son obstacle mobile et son exécution
physique ne sont pas rejoués. Un croisement ORCA parfaitement symétrique peut rester
bloqué : le test conserve ce résultat, sans prétendre que les acteurs arrivent.
L'avoidance utilise les formes natives capsule/boîte, centrées à mi-hauteur du corps.
Ground réserve la diagonale horizontale des boîtes ; Volume utilise une enveloppe
conservatrice autour du point d'ancrage aux pieds, qui peut refuser des passages étroits.
Les corps rendus et ces enveloppes ne remplacent pas la simulation physique Jolt.
Budgets : 2 millions de triangles, 4 096 objets, 128 acteurs importés, 8 annulations sous budget
géométrique, 200 000 primitives par vue, 10 000 positions de trace par acteur.
Les captures de validation et limitations sont suivies par `EDIT-001`.

Le preset `editor-lint` active les mêmes règles Clang-tidy strictes que le moteur :
`cmake --preset editor-lint`, puis `cmake --build build/<OS>/editor-lint --target beyond-the-stars.editor beyond-the-stars.editor-tests beyond-the-stars.editor-input-tests`.

Voir [l'audit des outils remplacés](TOOL_AUDIT.md).
Preuves du lot : [tests et images Windows/Linux](../../test/benchmarks/reports/editor-20260914/README.md).
Évolutions : [objets et régions](../../test/benchmarks/reports/editor-objects-20260914/README.md),
[corps et programmes](../../test/benchmarks/reports/editor-agents-20260914/README.md).
[Interactions](../../test/benchmarks/reports/editor-interactions-20260914/README.md) ;
[surfaces détaillées et corridors](../../test/benchmarks/reports/editor-regions-20260914/README.md).
