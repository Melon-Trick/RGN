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
