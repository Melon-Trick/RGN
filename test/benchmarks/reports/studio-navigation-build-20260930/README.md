# ARCH-001 — construction Studio autonome

Base `b5f39eda`, Windows ARM64 Release. `INavigationBuilder` sépare Ground,
variantes par capacités, Volume et inspections de la simulation. Cible autonome
sans Document/Runner/Jolt ; les consommateurs partagent le résultat propriétaire.
Publication, collision et admission des agents restent au Runner.

- `editor-build` final : 5/5, GUI compilé, 5,90 s (après build initial 50,48 s).
- `editor-actors` : 6/6, 59,22 s, dont 44,05 s de tests historiques.
- 144 rapports fraîchement régénérés identiques à la référence hors champs de
  chronométrage `_ms`/`_ns` ; empreintes et liste exacte dans `comparison.json`.
- Onze unités clang-tidy passent, seuil cognitif 25 dans les étapes nouvelles.
  Includes corrigés sans suppression ; échec environnemental WinError 5 du
  premier replay conservé, relance autorisée réussie.
- Contrat réel : scène vide, domaines mixtes, variantes partagées/distinctes,
  ownership du snapshot précédent, refus des capacités, scène de vol seule.

Aucun changement d'algorithme ou d'ABI ; aucun gain de performance revendiqué.
Jobs, rendu et autres responsabilités Runner restent sous ARCH-001.
