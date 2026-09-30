# ARCH-001 — commandes de sélection Studio

Base `000b3e13`, Windows ARM64 Release. Entrée `PointerInput` explicite,
adaptateur ImGui et commandes séparés : picking, inspection, drag, sélection,
placement d'agent et de cible. Cible `bts_editor_selection` sans lien graphique.
Les commandes restent un consommateur d'Application ; aucune prétention à en
faire un service de domaine indépendant. Les algorithmes d'édition restent dans Scene.

- `editor-rendering` final : 6/6, GUI compilé, 8,20 s au total.
- Anciens gestes ImGui rejoués ; nouvelles observations couvrant occlusion/xray,
  distinction orbit/popup, points de vol, remplacement de waypoint et refus des
  plafonds 128 agents/256 points sans mutation de révision.
- Six unités clang-tidy passent, seuil cognitif 25 pour les commandes.
- Garde transitif interdit ImGui/ImGuizmo/Sokol dans les commandes ; fixtures
  négatives incluses. Les recettes et ressources graphiques sont inchangées.

Admission Runner et audit global ARCH-001 restent ouverts. Aucun gain de vitesse
ni changement de navigation annoncé. Les rapports conservent les diagnostics
initiaux d'includes, corrigés avant le passage final.
