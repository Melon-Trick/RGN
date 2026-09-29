# PrioritÃ© du budget d'exÃ©cution des formations

Le transport C construisait un programme sur un ledger A, puis remplaÃ§ait le
ledger B explicite des appels step/update par A. Les faÃ§ades Engine et Service
remplaÃ§aient aussi B par leur budget global. Aucun contrat ne justifiait cette
prioritÃ© implicite.

La correction conserve le budget explicite et utilise le budget retenu seulement
en son absence. Les SharedBudgetAllocator retiennent eux-mÃªmes l'Ã©tat du ledger
jusqu'Ã  la destruction du dernier buffer.

Preuves isolÃ©es conservÃ©es :
- `before.log` : le test C A=64 Mio puis B=1 octet Ã©choue avant correction.
- `engine-before.log` : les Ã©tats retournÃ©s n'imputent pas B avant correction.
- `engine-after.log` : deux replays Engine passent aprÃ¨s correction, chaque rÃ©sultat
  imputÃ© Ã  B ; observations dÃ©calÃ©es refusÃ©es et arrivÃ©e commune conservÃ©es.

Le checkpoint C/Java commun est confiÃ© Ã  l'orchestrateur ; ces preuves isolÃ©es
ne couvrent pas encore son rÃ©sultat.
