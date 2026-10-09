# État initial du consommateur piloté : masquage réparé

LINT-002, 9 octobre 2026. Le test API C piloté nomme son état de mouvement
`initialMotion` ; les callbacks gardent leur paramètre `initial`. Même état
fourni, mêmes assertions. Deux diagnostics `-Wshadow` sont réparés sans suppression.

Flags CMake GCC13 Release stricts : [avant refusé](driven_motion_api_tests-before.log),
[après accepté](driven_motion_api_tests-after.log), [commandes](driven_motion_api_tests.json).
Le consommateur passe dans les 36 tests natifs coordination de la reprise CBS.
