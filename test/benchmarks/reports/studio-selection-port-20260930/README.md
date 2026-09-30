# ARCH-001 — port de commandes de sélection

Base `f253b853`, Windows ARM64 Release. `ISelectionHost` remplace Application
pour pose affichée, pause, publication et erreur. `SelectionContext` emprunte
l'état du propriétaire pendant le geste ; aucune copie différée ni changement
de visibilité en cas d'exception. Le lookup de sélection est partagé avec les
panneaux, sans duplication du contrôle d'index.

- `editor-rendering` final : **7/7**, **8,50 s**, GUI compilé.
- Substitution liée à `bts_editor_selection`/Scene, sans Runner, Application, GUI
  ni Jolt : pose fournie par l'hôte, inspection sans mutation, pause et publication
  via le port. Anciennes interactions ImGui et limites/occlusion/vol rejouées.
- Huit unités clang-tidy passent ; includes, noms de paramètres et écriture explicite par la référence du contexte corrigés.
- Garde transitif interdit Application/Runner et les backends UI, avec fixtures
  négatives. L'adaptation concrète est uniquement dans `viewport/input/selection`.

Le profil élargi comporte désormais 22 contrôles ; son passage précédent était
21/21 avant ce port. Ce lot rejoue les sept contrôles pertinents, sans prétendre
avoir relancé le profil complet. Aucun calcul de navigation ou rendu modifié.
L'audit global et les autres responsabilités de session restent ouverts.
