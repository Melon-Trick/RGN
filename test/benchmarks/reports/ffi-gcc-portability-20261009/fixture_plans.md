# Plans empruntés des fixtures : précondition vérifiée

LINT-002, 9 octobre 2026. Les fixtures d'arrivée, détour, préparation et
exécution de réservations copiaient directement un observer de plan nullable.
GCC13 Release refusait ces quatre unités sous `-Wnull-dereference -Werror`.
L'accès partagé `rgn::test::requiredMotionPlan` vérifie la présence avant de
retourner une référence empruntée jusqu'à la prochaine mutation du contrôleur.
Les mêmes plans, scénarios et assertions sont conservés.

Compilation **objet optimisée**, avec les flags CMake d'origine :

- [Arrivée : commandes et résultats](physical_arrival_tests.json).
- [Détour : commandes et résultats](physical_detour_tests.json).
- [Préparation : commandes et résultats](intent_preparation_tests.json).
- [Exécution : commandes et résultats](reservation_execution_tests.json).

Chaque reçu conserve empreintes, refus avant et acceptation après ; les logs
portent les mêmes noms avec `-before.log` et `-after.log`. Les 36 contrats
natifs du scope coordination passent ensuite dans le lot de reprise CBS.
Aucune logique de production modifiée, pas de qualification globale.
