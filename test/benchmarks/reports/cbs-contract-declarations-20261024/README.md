# Déclarations du contrat-test CBS — 24 octobre 2026

Sur `e9111980`, sept constats du test de budget et un constat de durée de vie dans son consommateur sont reproduits. Les trois revues complètes Clang22 passent après correction, sans filtre local ni suppression de règle.

Les deux points d’entrée du driver partagent maintenant `cbs_domain_contract_tests.h`, qui remplace le header limité au support des paires ;aucun header supplémentaire au total. Les trois consommateurs incluent ce contrat. La déclaration recopiée dans le driver disparaît. `budgetContracts` conserve sa liaison externe et son appel effectif :le rendre statique aurait cassé ce contrat entre unités. Les six déclarations de types utilisées par le budget proviennent de leurs propriétaires directs.

Le wrapper de test `OwnedSnapshotPassWork` explicite destructeur par défaut et déplacements supprimés. Les copies déjà supprimées rendaient déjà ces déplacements impossibles. Cette fixture impose à la composition générique de construire le workspace en place ;elle n’établit aucune exigence nouvelle de stabilité d’adresse pour le type de production.

Cinq catégories conservées :Clang8→0 ;déclarations partagées et corps/assertions inchangés ;probes de layout/ownership avant/après sur les deux OS ;six objets de test et deux archives natives complètes identiques ;quatre contrats CBS avant/après par OS,soit16 exécutions. Les probes gardent1552octets,alignement8,ni copie ni déplacement,destruction noexcept et construction depuis le span. Aucun test miroir permanent ajouté.

La découverte CMake/CI/scripts/docs/tests ne trouvait que deux consommateurs du header retiré,tous mis à jour. Sources et garde de déclaration partagée n’importent aucun algorithme. Code de production,réglages,ABI,quotas et dispatch inchangés. Les archives conservent la [qualification précédente](../ground-zero-sampling-20261024/README.md) ;pas de nouveau passage Java/Recast/benchmarks déclaré pour ces seules déclarations de test. Aucune perfection globale ou physique annoncée.

LINT-002/ARCH-001/PLAN-001 restent ouverts ;le relevé global8fea4def est daté. Les autres consommateurs et constats de l’inventaire restent à traiter.120 cases cochées/102 ouvertes,11 tickets actifs.

[Qualification](qualification.json) · [Sources et preuves](evidence.zip) · [Vérificateur](verify.py).

```powershell
python test/benchmarks/reports/cbs-contract-declarations-20261024/verify.py --check-source
```
