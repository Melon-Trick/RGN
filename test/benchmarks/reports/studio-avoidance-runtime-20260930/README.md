# ARCH-001 — port de composition avoidance Studio

Base `7cfc70f3`, Windows ARM64 Release. Le Runner possède `IAvoidanceRuntime` ;
l'adaptateur ORCA est le seul propriétaire Studio de `LocalAvoidanceSystem`.
Il expose le solveur natif et ses capacités physiques/préparation/pas différé,
et adapte le pas borné au volume. Algorithmes et ABI C/Java restent inchangés.
L'ownership reste unique ; le Runner joint les travaux avant reset/destruction.

- Contrat autonome : **960 pas** (480 bornés, 480 non bornés), deux agents opposés,
  résultats de position/vitesse identiques à l'appel natif direct à chaque pas.
- `editor-avoidance-runtime` final : 3/3, gardes compris, 2,99 s compilation incluse.
- `editor-motion` : 5/5, GUI compilée, continuations et parité différée vérifiées,
  120,71 s au total (build 44,48 s, tests 75,30 s).
- `editor-actors` : 6/6, 74,38 s au total (build 29,96 s, tests 43,68 s).
- **144 rapports fraîchement régénérés identiques hors chronométrages** à la
  référence du lot précédent ; empreintes et exclusions dans `comparison.json`.
- Neuf consommateurs conservent leurs corps après substitution du port ; onze
  unités clang-tidy passent. Les premiers diagnostics d'includes et de membres
  spéciaux sont conservés, corrigés sans suppression de checks.

Le garde interdit le retour au type concret dans le Runner et les dépendances
du runtime vers les orchestrateurs. Le test se lie sans Runner, scène, Jolt ou
graphique. Il ne revendique aucun gain de performances ni nouveau mode public.
ARCH-001 reste ouvert pour les autres responsabilités et la revue transversale.
