# Durée de vie des routes du rejeu édité

REG-002 / LINT-002, 9 octobre 2026. Le générateur de preuve parcourait
`engine.route(...)->path.points` depuis un optional temporaire. En C++20,
le propriétaire était détruit avant la boucle ; GCC13 Release diagnostiquait
le pointeur pendant et l'initialisation incertaine. Le résultat de route est
désormais conservé pendant le parcours et son existence vérifiée.

Compilation objet avec les flags CMake stricts : [avant refusé](reservation_replan_tests-before.log),
[après accepté](reservation_replan_tests-after.log), [commandes](reservation_replan_tests.json).
Rejeu natif **avec export activé**, aller et retour après édition : deux agents
arrivent en 204 pas dans chaque sens, refus atomiques conservés ; le scope
coordination natif passe ses 36 contrôles. [Log](replan-route-evidence.log),
[positions mesurées](replan-route-evidence.csv).

![Replanification sur le monde édité](replan-route-evidence.png)

Routes de deux agents en couleurs, ancienne route en pointillés, arrivée en
étoile ; le panneau droit montre les vitesses mesurées. Pas de gain de temps
revendiqué, aucune modification de navigation en production.
