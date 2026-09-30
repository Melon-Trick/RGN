# ARCH-001 — backend graphique propriétaire

Base `37a1af87`, Windows ARM64 Release / D3D11. `IViewportRenderer` remplace les
ressources globales du viewport. Application possède le backend, détruit avant
l'environnement Sokol ; jobs et simulation sont libérés avant ce propriétaire.
Le backend possède deux contextes, leurs pipelines et cibles. Le contrôleur de
fenêtre ne dépend plus de Sokol ; les gardes empêchent la dépendance inverse.

- `editor-rendering` : 5/5 ; 27,10 s initial, 6,43 s final avec GUI compilé.
- Quatre unités clang-tidy passent ; garde cognitif 25 sur le backend.
- Captures natives Ground et Volume identiques pixel par pixel aux références
  antérieures aux extractions de rendu/caméra. Empreintes conservées.
- Onglet terrain capturé et inspecté : grille, sélection et programme affichés.
  Les trois processus se ferment normalement, aucun diagnostic graphique dans
  stderr. Cela ne constitue pas une mesure exhaustive de mémoire GPU.

La portée est le backend Windows disponible ; Metal/OpenGL restent les backends
existants, non exécutés ici. Pas de nouvelle fonctionnalité ni de gain de vitesse
annoncé. Interactions du viewport et orchestration Runner restent sous ARCH-001.
