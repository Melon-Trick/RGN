# Priorité du budget d'exécution des formations

Le transport C construisait un programme sur un ledger A, puis remplaçait le
ledger B explicite des appels step/update par A. Les façades Engine et Service
remplaçaient aussi B par leur budget global. Aucun contrat ne justifiait cette
priorité implicite.

La correction conserve le budget explicite et utilise le budget retenu seulement
en son absence. Les SharedBudgetAllocator retiennent eux-mêmes l'état du ledger
jusqu'à la destruction du dernier buffer.

Preuves isolées conservées :
- `before.log` : le test C A=64 Mio puis B=1 octet échoue avant correction.
- `engine-before.log` : les états retournés n'imputent pas B avant correction.
- `engine-after.log` : deux replays Engine passent après correction, chaque résultat
  imputé à B ; observations décalées refusées et arrivée commune conservées.

Le checkpoint commun `formation-budget/20260929-122453-8d2dca83` passe
**12/12 contrats et Java complet en 23,55 s**. Clang-tidy passe sur les cinq
unités après correction du type entier de la fixture ; ce dernier ajustement
est rejoué séparément, **1/1 en 1,76 s** (`122613-f6212f12`).
[Commandes, sorties et portée](../integrated-planning-20260929/README.md).
