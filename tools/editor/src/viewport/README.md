# Adaptateurs de viewport Studio

- `window.cpp` : composition des onglets et ordre d'une frame.
- `input/frame.h` : contexte emprunté d'une frame UI, aucun GPU ni navigation possédé.
- `input/chrome.cpp` : barre d'outils, admission de zone et gestes de caméra.
- `input/gizmo.cpp` : admission et transaction de transformation d'objet.
- `input/pointer.cpp` : palette, rayon et routage vers l'édition existante.
- `input/terrain.cpp` : adaptation des gestes en pinceau/placement, checkpoints conservés.
- `input/presentation.cpp` : texture, dessin et annotations via le renderer.
- `scene_view.cpp` : adaptation lecture seule des données vivantes ou historiques.
- `sokol` : backend et ressources propres ; aucune dépendance à Application/Runner.

Les étapes UI restent des adaptateurs ImGui/ImGuizmo. Elles composent les contrats
Scene/Camera/Renderer ; elles ne recopient pas leurs calculs. Les algorithmes de
pinceau restent sous `scene/terrain`, pas dans ces contrôleurs. Les commandes de
sélection et placement vivent sous `selection`, sans lecture globale ImGui.
`PointerInput` porte une observation ; `input/selection.cpp` la capture. Picking,
drag, sélection et placement ont leur unité ; leur ordre est fixé par le contrôleur.
`SelectionContext` emprunte document et état d'édition pendant le geste.
`ISelectionHost` expose pose affichée, pause, publication et erreur. Seul
`input/selection.cpp` adapte Application à ce port ; les commandes n'importent
ni Application, ni Runner, ni ImGui. `bts_editor_selection` se lie à Scene seule,
avec contrat autonome de substitution et gardes transitifs négatifs.
La recherche de l'acteur sélectionné est partagée avec les panneaux Application.

La cible `bts_editor_viewport_controls` permet de rejouer de vrais événements
ImGui sans fenêtre ni contexte graphique. La fenêtre choisit l'ordre : toolbar,
zone, caméra, image, gizmo, palette, rayon, popups puis rendu. Seuil cognitif 25.
