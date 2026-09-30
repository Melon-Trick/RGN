# Dessin de scène indépendant

`ISceneView` fournit des vues empruntées et en lecture seule : monde, édition,
acteurs vivants/historiques, inspections, réservations et champs. Sa durée de
vie couvre un appel de dessin sur le thread propriétaire. Le renderer ne reçoit
ni Application, ni Document, ni Runner. Les bornes restent évaluées à la demande.

`IRenderSink` reçoit les commandes immédiates (pipeline, batch, couleur, sommets).
Le backend possède son contexte et ses ressources. `drawScene` compose des étapes
terrain, navigation, acteurs et coordination ; `DrawContext` partage uniquement
budget, filtres, couleurs et primitives. Les scènes/snapshots ne sont pas copiés.
Le budget et l'ordre historiques sont conservés, y compris les overlays de grille.

Adapter un autre backend revient à implémenter le sink. Un autre consommateur
GUI/headless fournit `ISceneView` ; l'adaptateur `viewport/scene_view.cpp` sélectionne
les données de timeline sans exposer la simulation au dessin. Ajouter une couche
revient à ajouter sa recette dans son propriétaire, utiliser les primitives et
le budget partagés et la composer au bon passage (opaque/translucide/lignes).

Cible `bts_editor_rendering` sans ImGui/Sokol/Jolt/Runner. Tests par un sink
collecteur substituable et des vues synthétiques ; captures réelles Ground/Volume
complètent les contrats. Clang-tidy impose 25 dans les recettes. La fenêtre,
les contrôles souris, la caméra et les ressources backend restent hors module.

`IViewportRenderer` possède les surfaces graphiques ; la composition `main`
installe le backend Sokol dans Application après ouverture de l'environnement.
Sa destruction précède la fermeture de cet environnement. `image` reçoit un
index valide et des dimensions positives ; les handles restent empruntés jusqu’au
redimensionnement/destruction. `render` reçoit caméra et scène synchrones.
Le backend Sokol possède deux surfaces (navigation/terrain), sous
`src/viewport/sokol`, sans dépendre d'Application ou du Runner. Le contrôleur
`viewport/window.cpp` ne contient plus de ressources ni d'appels Sokol.
