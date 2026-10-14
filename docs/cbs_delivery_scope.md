# Périmètre de livraison CBS

Décision utilisateur du **14 octobre 2026**, PLAN-001 / ARCH-001.
La référence opérationnelle est le mode `bounded_arrival` déjà livré. La
résolution des huit grands optimums exacts et l'épuisement de toutes les pistes
d'optimisation sont retirés des critères de clôture. Ce choix de produit ne
démontre aucune impossibilité mathématique de résoudre les cas exacts.

## Critères acceptés et preuves

Le sous-périmètre des huit catalogues à 24 agents est **clos et validé** sur
les preuves conservées des 13/14 octobre. Le facteur 1,25, la durée 1 s et 64 Mio sont
les choix explicites des fixtures qualifiées. Chaque utilisateur choisit ses
paramètres publics ; aucun défaut du schéma, mode, seuil ou ABI n'est changé.

| Catégorie | Critère de livraison | Preuve retenue |
| --- | --- | --- |
| Qualité/configuration | Plan certifié borné sur le catalogue fini préparé, facteur et budgets réellement consommés | [Garantie bornée publique](../test/benchmarks/reports/cbs-bounded-public-20261007/README.md), [palier et configuration](../test/benchmarks/reports/cbs-realistic-milestone-20261013/README.md) |
| Sécurité/exécution | Huit catalogues, 192 arrivées, extrémités et enveloppes de mouvement, oracle indépendant de collision balayée | [Rejeu du 14 octobre](../test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md) |
| Ressources | Admission au ledger, ownership/rollback/libération, plafonds de recherche consommés, préparation mesurée séparément | [Budgets et échéance](../test/benchmarks/reports/cbs-adaptive-budget-20261012/README.md), [contrats de stockage](../test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md) |
| Consommateurs | 191 contrats, dont 102 Studio/24 scènes, C++/C/Java FFM et publication locale ; Recast édité dans les deux sens | [Dernière qualification](../test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md) |
| Non-régression | 21 contrats historiques et 21 comparaisons contrôlées, workloads/seuils conservés ; huit refus exacts conservés | [Comparatifs et refus](../test/benchmarks/reports/connectivity-packed-adjacency-20261014/README.md) |

Ces résultats sont hérités des campagnes identifiées, pas de nouveaux replays
après cette décision documentaire. La garantie de qualité concerne l'objectif
du catalogue fini, pas tous les chemins possibles ni la latence physique.
La durée CBS exclut la préparation et reste coopérative ; 64 Mio désigne son
stockage de recherche, pas le RSS de l'application ni sa mémoire totale.

## Capacités et limites conservées

- Le mode exact et ses régressions demeurent utiles : ils restent publics.
  Une requête explicite exacte garde ses garanties et son refus de budget ;
  aucune substitution silencieuse par une solution bornée.
- Les huit grands exacts restent **refusés**, non résolus. Le retrait de leur
  obligation de résolution ne transforme ni `budgetExceeded` en succès ni
  un test négatif en arrivée. Les essais datés à 1 s/5 s restent accessibles.
- Aucun seuil de sécurité ou de qualité n'est relâché. EES reste retiré et
  les prototypes rejetés ne deviennent pas une nouvelle dépendance.
- Le corpus ne garantit pas toute géométrie, toute combinaison de capacités,
  un temps réel strict, la GUI interactive ou un moteur physique hôte externe.
  Le GPU, la mémoire transversale et les autres obligations de PLAN-001/ARCH-001
  restent suivis séparément.

## Suite du travail

Reprendre PLAN-001 dans l'ordre convenu, en commençant par les blocages locaux
Ground de congestion/réservations documentés dans
[remaining.md](../remaining.md). Les coûts futurs de préparation/recherche
sont optimisés lorsqu'une mesure révèle un problème produit concret ; un
optimum exact sur ces huit cas n'est plus le test de réussite obligatoire.
Les modifications restent sous contrats partagés et architecture modulaire,
avec choix utilisateur C++/C/Java/Studio et validation adaptée au périmètre.

Cette décision clôt un **sous-périmètre**, pas les tickets entiers PLAN-001
ou ARCH-001 ; aucun ticket actif n'est retiré et aucun registre de tickets
clos n'est créé.

Validation documentaire sur `ab5808a2` :
`python tools/test/development.py --scope docs` passe ; 512 liens locaux
vérifiés, sources natives identiques aux SHA retenus et quatre archives de
qualification vérifiées par SHA. Aucun build, rejeu fonctionnel ou changement
de comportement après cette décision ; les campagnes du tableau restent
les preuves de qualification.
