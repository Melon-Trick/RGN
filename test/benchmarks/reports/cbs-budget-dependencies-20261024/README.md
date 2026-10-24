# Dépendances directes des budgets CBS — 24 octobre 2026

Sur `6224852f`, les trois propriétaires de politiques de budget produisent12 diagnostics Clang-tidy22 :types et primitives utilisés par transitivité. Ils incluent maintenant leurs déclarations propriétaires :paramètres/modes CBS, statut de requête, `chrono` et `cstddef`. Les trois revues strictes passent sans suppression ni modification de règle.

Quatre catégories :reproduction Clang12→0 ;corps de fonctions inchangés hors imports/espaces vides et contrat statique partagé conservé ;six objets GCC et deux archives natives complètes bit à bit identiques Windows/Linux ;quatre contrats existants avant/après par OS (domaine,composition,optimum borné,catalogue), soit16 exécutions. Aucun test miroir ajouté.

Budgets fixes,échéances automatiques,saturation du cache,priorités de refus,callbacks et crédits gardent leurs calculs. Aucun réglage,API,ABI,propriétaire de tentative ou dispatcher modifié ;pas de nouvelle famille d’algorithmes. Ce lot améliore la déclaration des dépendances,sans revendication de gain CPU. Les archives identiques conservent le [code natif récemment qualifié](../ground-zero-sampling-20261024/README.md) ;aucune nouvelle campagne Java/Recast/performance n’est prétendue ou nécessaire à ces seuls imports.

LINT-002 reste ouvert :le relevé global8fea4def reste daté. La fixture `cbs_budget_contract_tests.cpp` conserve six dépendances à déclarer et un point d’entrée partagé à formaliser :`budgetContracts` est appelé depuis une autre unité,il ne faut pas le rendre statique pour taire l’alerte. Les sept diagnostics restent à traiter sous leur contrat. Les neuf grands Ground et ARCH-001/PLAN-001 restent ouverts ;120 cases cochées/102 ouvertes,11 tickets actifs.

[Qualification](qualification.json) · [Preuves,commandes et sources](evidence.zip) · [Vérificateur](verify.py).

```powershell
python test/benchmarks/reports/cbs-budget-dependencies-20261024/verify.py --check-source
```
