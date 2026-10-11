# CBS : relaxation commune de coût sans frontière de boîtes

**11 octobre 2026 · PLAN-001 / ARCH-001 · base `be2dc39b`.**
Noyau C++ maison isolé, aucun moteur externe intégré et aucune activation native.
Les dix grands bornés/216 arrivées du moteur livré restent la référence ; les huit
grands exacts restent ouverts. Ce lot poursuit la [fondation](../cbs-core-guided-foundation-20261011/README.md).

## Changement et limites

Le prototype remplace l'énumération des boîtes par un modèle de coût commun.
Chaque contradiction devient une disjonction de coûts individuels à dépasser.
Le modèle mémorise seulement les paliers mentionnés, leurs implications d'ordre
et les clauses apprises ; il calcule leur minimum conjoint avant la requête
suivante au catalogue. Il n'énumère pas tous les ticks d'une grille de coût.
L'identité ordonnée des gardes est un kernel commun aux budgets individuels,
aux paliers du modèle et aux seuils globaux. Les seuils égaux réutilisent leur
garde et les seuils ordonnés partagent leurs preuves par implications ; les
gardes non demandées conservent une phase facultative négative.
Recherche, relaxation et composition ont leurs fichiers propriétaires.
La recherche reçoit une factory sous `CoreCostRelaxationFactory` et utilise
`CoreCostRelaxation`, sans inclure le solveur de coût concret ; le backend
booléen est aussi choisi à la composition. La conformité au contrat
de recherche est contrôlée à la compilation.
L'ancien `core_search.h` est retiré de cette composition privée et conservé dans
la référence précédente. Aucun mécanisme vivant de production n'est supprimé
avant qualification de son remplacement.

Sur quatre paires indépendantes, l'optimum reste4 avec cinq appels au catalogue,
contre31 états admis par la frontière précédente. Ces admissions ont des sens
différents : branches auparavant, requêtes au catalogue maintenant. Le travail
privé reste consigné dans les logs ; ce lot ne revendique pas un gain CPU.
Le moteur de coût propage aussi un palier impossible avant décision et apprend
une raison gardée par le seuil utilisé.

**Les huit grands modèles refusent encore à1M et à100M d'unités privées.**
La relaxation commune reste insuffisante pour prouver leurs coûts dans ces caps.
Les pics PMR sont consignés par cas dans le résumé ; ce sont des mesures à
interruption, pas à résolution complète et pas du RSS. Le pic ne qualifie pas
une supériorité de performance. Les ressources et les unités publiques du parent
natif restent à qualifier. Les modèles réutilisent des certificats déjà appris,
sans nouveau rejeu géométrique, physique hôte ou arrivée Studio.

## Cinq catégories de preuve

1. **Objectif conjoint.**1200 catalogues de2–4 acteurs, deux routes, dates0–2
   et facteurs de coût1/1000000000 ; optimalité ou impossibilité comparées à
   l'énumération indépendante,4800 seuils avant/après l'optimum. Les trois regroupements de paires indépendantes
   conservent leurs optima2/3/4 en3/4/5 requêtes.
2. **Propagation et raisons.**Quatre contrôles avec ordre d'acteurs inversé et
   échelle1/1000000000. La référence sans propagation prend une décision et
   échoue à la régression (sortie2) ; la version retenue en prend zéro et passe.
   Les paliers rejetés et le modèle final sont identiques. Les96000 requêtes
   d'hypothèses et14400 budgets individuels de la fondation sont rejoués avec
   leurs oracles indépendants et leurs contrôles d'absence de fuite.
3. **Admission et stockage.**320 caps de travail local et320 préfixes parent,
   32 caps de requêtes et dix caps mémoire ;320 refus locaux, quatre refus
   de requêtes et huit refus mémoire dans la suite de recherche. Aucun refus
   ne devient UNSAT et les propriétaires sont libérés après interruption.
   Les anciennes suites de quotas, nombres extrêmes et cycle de vie passent.
4. **Architecture et anciens consommateurs privés.**La recherche dépend de
   `CoreBudgetCatalog` à trois opérations et du port `CoreCostRelaxation` ; le modèle de coût dépend du contrat
   `LearnedBooleanSolver` et sa théorie satisfait `BooleanTheory`. Les seuils
   sont temporaires et les lemmes incluent leur garde. Les contraintes de coût
   ne recopient pas le calcul physique. Les anciennes30000 optimalités,
   90000 seuils froids,720 fusions et2160 seuils de fusion passent.
   Les sept fixtures passent GCC13 strict et Clang22 ASan/UBSan ; la complexité
   cognitive Release du noyau final passe à25. Les coûts admis restent sur
   une grille positive avec objectif maximal agrégé au plus2^53−1.
5. **Modèles à24 acteurs.**Huit modèles aller/retour, corps mixtes, ordre et
   repère variés, sous1M puis100M ; les16 refus restent retenus avec inputs,
   sorties et empreintes du runner. Les optimums du [rapport global](../cbs-global-oracles-20261011/README.md)
   restent des comparateurs, pas des réussites de ce moteur. Aucune campagne
   physique inchangée n'est répétée ou présentée comme une nouvelle qualification.

## Prochaine action

Renforcer la relaxation et sa propagation avec les bornes certifiées du catalogue,
en réutilisant les services communs et en expliquant leurs contraintes de coût.
Rechercher un progrès sous les caps originaux sur les huit modèles avant toute
substitution native ; ensuite conserver les dix bornés et vérifier la parité
C++/C/Java/Studio, les objectifs et les quotas publics. Une campagne finie
ne garantit pas la résolution de toutes les situations sous un budget fixe.
PLAN-001 et ARCH-001 restent ouverts, sans nouveau mode ni exception de scène.

## Reproduction

[summary.json](summary.json) contient les métriques et empreintes des sources.
`evidence.zip` conserve logs, receipts, commandes et les16 modèles normalisés ;
`producers.zip` contient les sources et la référence sans propagation.
Extraire `retained/` dans `build/cbs-cost-master-20261011` d'un checkout à la base
indiquée, puis exécuter `build.py`/`final_verify.py` avec GCC ou `verify_core.py`
et `review_core.py` sous WSL. Rejouer les `model.txt` avec `main.exe 1000000`
ou `100000000`. Les caps d'admission du protocole limitent4096 requêtes au
catalogue ; chaque visite du modèle booléen/coût consomme aussi le budget privé.
`manifest.json` identifie chaque entrée ; CRC et SHA-256 sont vérifiés par
`retain_master.py`. Cette composition demeure un diagnostic hors CI publique.
