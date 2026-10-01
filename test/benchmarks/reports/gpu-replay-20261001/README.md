# PLAN-001 — rejeu CPU/Vulkan/Studio

Windows ARM64 Release, Qualcomm Adreno X1-45 matériel : **8/8 tests** passent,
via `python tools/test/development.py --scope compute-gpu`. Bibliothèques et
manifeste Vulkan identiques à la [campagne profilée](../gpu-compute-20260928/README.md).

- CPU et GPU : arithmétique binary64, connectivité, égalités de coûts,
  limites mémoire/travail et réutilisation sans nouvelle soumission.
- Recast Dungeon/Undulating : **1 024 requêtes** comparées, Ground et Volume,
  deux directions, avant/après modification ; statuts et corps certifiés.
- Studio : **80 replays physiques**, dont 24 Vulkan, avec persistance,
  partage des champs et refus explicites sous budgets.

Les journaux, CSV natifs et empreintes sont conservés. Ce passage vérifie le
comportement ; ses temps concurrents ne sont pas une nouvelle mesure de gain.
Le profil échoue en l'absence de matériel compatible et ne substitue pas le CPU.

Le backend livré calcule des champs Bellman-Ford et construit l'index CSR des
arêtes publiées. Voxelisation, coûts des providers, capture fine, projection,
certification des corps et réparations LPA*/D* Lite restent CPU. Le profilage
précédent ne justifiait pas une sélection GPU automatique sur cet Adreno.
Linux/macOS et autres pilotes demandent leurs propres validations.
