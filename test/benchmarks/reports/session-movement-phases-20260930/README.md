# ARCH-001 — suivi et départs de session

Base `f48c9f05`, Windows ARM64 Release, ABI publique inchangée.

`StepContext` partage entrées empruntées et publication du résultat entre les
étapes d'action et de mouvement. `MovementStep` sépare admission de la route,
calcul par les exécuteurs existants, rejet, fin de segment et départ de transition.
Le freinage physique, la conservation des réservations et les contrôles de
capacités/budget gardent leur ordre et leurs diagnostics.

- `coordination` : 30/30 natifs avec Java, total 53,91 s (build 32,31 s).
- `session-actions` : 7/7, dont consommateurs Studio et corpus Recast de
  déformation, total 48,74 s (build 4,33 s, tests 43,70 s).
- Huit unités clang-tidy passent après correction des includes directs.
- Complexité cognitive `updateImpl` : 113 → 57 → **13**. Les nouvelles étapes
  mouvement plafonnent à 14, celles d'action à 20 ; garde locale à 25.
- Neuf comparaisons vérifient les corps après adaptation du contexte : cinq
  étapes de mouvement et quatre étapes d'action préexistantes.

L'archive contient les journaux complets, diagnostics initiaux, mesures AST et
comparaisons de corps. Aucun gain de vitesse n'est revendiqué. Il reste à revoir
les autres responsabilités de session, le Runner, le rendu et la couverture
globale ARCH-001 ; les limites fonctionnelles PLAN-001 restent ouvertes.
