# ARCH-001 — dessin des couches Studio

Base `aa8f67cd`, Windows ARM64 Release, backend D3D11 existant. Recettes de rendu
séparées en terrain, navigation, acteurs et coordination. `ISceneView` expose
les données empruntées ; `IRenderSink` reçoit les commandes. Le renderer se lie
sans Application, Document, Runner, ImGui, Sokol ou Jolt. L'adaptateur applique
les poses, routes et traces de la timeline, sans reconstruire de navigation.

- `editor-rendering` final : 5/5, GUI compilé, 7,06 s au total.
- Sink substitué : batches équilibrés, sommets/couleurs finis, budget par primitive,
  régions filtrées, navigation périmée masquée, point/ligne/triangle/boîte xyz-bit.
  Les bornes cachées ne sont pas calculées (évite un parcours du terrain par frame).
- Neuf unités clang-tidy passent ; fonctions des recettes au seuil standard 25.
  Découpage d'après les responsabilités, sans hausse du seuil ni suppression.
- Deux captures natives 1600×1000, `slalom-gates` et `flight-offset-rings` :
  images intégrales **identiques pixel par pixel** à la référence. SHA-256 et
  captures avant/après conservées, images inspectées visuellement.
- Diagnostics initiaux (include implicite et complexité) conservés, corrigés.

Ce lot conserve l'ordre, la géométrie, les couleurs et le comptage existants.
Il ne mesure pas un gain de vitesse et ne certifie pas tous les pilotes GPU.
Caméra, lifecycle des ressources et contrôles de fenêtre restent ouverts.
