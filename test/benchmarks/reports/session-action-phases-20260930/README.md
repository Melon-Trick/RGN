# ARCH-001 — étapes d'action de session

Base `4aa04fc5`, Windows ARM64 Release, ABI 1.120 inchangée.

`ActionStep` porte un contexte interne emprunté pendant un seul appel : admission
de la proposition physique, suivi de l'action, interruption et certification de
réception ont des responsabilités séparées. Aucun état persistant ni interface
publique supplémentaire. La reprise du mouvement dans la même frame reste
réservée à une action physique réussie et une destination certifiée.

- `coordination` : 30/30 contrats natifs et suite Java passent, 62,08 s au total.
- `session-actions` : 7/7, dont continuations/réservations Studio et corpus Recast
  de déformation ; compilation 42,48 s, tests 43,41 s, total 86,69 s.
- Quatre unités clang-tidy passent. Complexité cognitive de `updateImpl` :
  113 → 57 ; les étapes extraites plafonnent à 20 (garde à 25).
- Quatre comparaisons de tokens préservent les étapes après réaffectation du
  contexte ; l'orchestration remplace les blocs par leurs appels nommés.
- Le premier build refusait le nom `.clang-tidy`. L'exception exacte de nommage
  est maintenant testée, avec refus conservé de `.clang-tidy.extra`.

L'archive conserve les rapports complets, le refus initial, les mesures AST,
le script d'extraction et le contrôle d'équivalence. Ses fichiers sont vérifiés
SHA-256 à l'archivage. Cette tranche ne clôt ni la méthode de suivi/départ, ni
ARCH-001, ni les limites fonctionnelles PLAN-001. Pas de gain de performance revendiqué.
