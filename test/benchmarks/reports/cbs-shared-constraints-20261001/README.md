# PLAN-001 — contraintes CBS partagées

Le catalogue à 128 participants dépassait 4 Mio après 25 admissions : chaque
partition de routes copiait une matrice temporelle de 128² valeurs sans la modifier.
Les matrices sont désormais immuables et partagées entre ces partitions. Une
branche temporelle alloue sa propre matrice, calcule la fermeture puis la publie.
La comparaison des clés reste fondée sur les valeurs, pas sur les pointeurs.
Toutes les allocations restent sur les budgets existants.

Windows ARM64 Release, référence `4cab6be5` :

- 2/16/64/128 participants, deux directions : succès ; même optimalité et
  mêmes refus atomiques. Le catalogue est composé de paires en conflit spatialement
  séparées ; ce n'est pas une preuve pour 128 agents dans une même porte.
- 128 : **65 admissions, 2 662 573 expansions, pic 1 003 896 octets**, sous les
  limites inchangées de 4 Mio et 4 millions d'expansions.
- 64 : pic **1 813 344 → 731 512 octets** ; mêmes admissions et expansions.
- **14 tests** passent : domaines, oracles d'optimalité, routes physiques et
  catalogues Recast Dungeon/Undulating à 2/4/8/16, aller-retour, avant/après édition.
- **32 contrats de coordination et Java FFM** passent, ainsi que clang-tidy.
- Huit alternances du workload 2/16/64 avec contrôle de référence : médiane
  de processus **260,62 → 264,19 ms**, dans les seuils historiques ; aucun gain
  temporel annoncé. Mémoire réduite et métriques fonctionnelles identiques.

Rejeu : `python tools/test/development.py --scope cbs-scale` puis `--scope coordination`.
Rapports, commandes, probe, ancienne matrice et journaux sont dans `validation.zip`.
Le rapport initial contient aussi l'essai de déformation 24/32, indépendant :
ce changement CBS ne corrige pas ses refus de terrain ou de budget.
