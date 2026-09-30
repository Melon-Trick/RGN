# Contrats de vue Studio — 30 septembre 2026

Base `05078490`, Windows ARM64 Release. ARCH-001 reste ouvert.

`view/view_options.h` possède les options de présentation, `view/layer_catalog.h`
les couleurs, libellés et clés de persistance. `document.h` conserve une valeur
`ViewOptions` sans définir sa politique ni la légende. La cible `bts_editor_view`
compile sans dépendance Engine, Jolt, ImGui ou Sokol ; son test est lié isolément.

Quatre comparaisons normalisées confirment les enums, configurations, légendes
et opérations inchangés. Les couleurs et clés de scène restent identiques.

Scope `editor-architecture` : compilation GUI/headless, 5/5 contrôles réussis
(vues isolées, contrats Recast/terrain édité/régions, interaction, huit replays
GUI/headless Ground/Volume édités et inversés, lanceur headless). Total 110,86 s.
Deux unités clang-tidy, headers de vue inclus, passent en warnings-as-errors.
Les contrats existants vérifient aussi la persistance des couches.

[Commandes, rapports et équivalences](validation.zip), archive SHA256 vérifiée.
Pas de changement de rendu revendiqué : la validation porte sur les contrats,
la compilation graphique et les données natives, pas une nouvelle capture GUI.
Les autres responsabilités Studio, Engine et la revue globale restent ouvertes.
