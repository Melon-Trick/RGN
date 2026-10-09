# Noms de callbacks empruntés : refus GCC réparés

LINT-002, 9 octobre 2026. Deux callbacks du transport C et un consommateur
historique de playback masquaient une variable du scope appelant. Les noms
locaux deviennent `encoded`, `reservations` et `pending` ; arguments, move,
retours, assertions et règles de prévision restent identiques.

Trois compilations isolées reprennent leurs flags CMake Release, avec
`-Wshadow -Werror`. Sources originales refusées, sources corrigées acceptées :

- Mouvement piloté : [avant](native_api_driven_motion-before.log), [après](native_api_driven_motion-after.log), [commandes](native_api_driven_motion.json).
- Publication préparée : [avant](native_api_prepared_reservations-before.log), [après](native_api_prepared_reservations-after.log), [commandes](native_api_prepared_reservations.json).
- Playback historique : [avant](playback_schedule_tests-before.log), [après](playback_schedule_tests-after.log), [commandes](playback_schedule_tests.json).

Références consignées dans les reçus. La qualification des consommateurs est
reprise séparément ; aucun test supprimé ni warning désactivé, pas de scan global.
