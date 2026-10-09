# Packages propriétaires CBS et mouvement — 9 octobre 2026

PLAN-001 / ARCH-001. Les préfixes de fichiers servaient de rangement dans un
répertoire privé plat. **158 headers** rejoignent leurs propriétaires ; la
racine `motion/control` passe de **78 à6 headers** du contrôleur commun.
Les réservations communes, formations, trafic et plannings sont séparés de CBS.
Les domaines, paires, bornes, contraintes et stratégies/rétention sont dans
leurs souspackages CBS. Les noms qui répétaient seulement le package sont
raccourcis. [Carte et frontières](../../../../native/internal/rgn/motion/control/readme.md).

La migration ne réduit pas à elle seule le volume algorithmique ni les besoins
mémoire. Le précédent lot avait regroupé cinq anciens headers de recherche
dans un contrat partagé. Ici, aucun algorithme ou test historique n'est retiré,
aucun wrapper aux anciens chemins n'est conservé ; les répertoires vidés sont
supprimés. API/ABI et chemins publics restent stables.

[Liste des déplacements](migration.json) depuis `13257c83`.
[Comparaison des 306 fichiers natifs concernés](native-equivalence.json) :
contenu identique après substitution des seuls chemins. CMake, scripts, CI,
imports, sources/tests et documentation courante sont découverts et migrés ;
les rapports historiques et références sous `build/` restent inchangés.

Quatre catégories de validation :

1. **Frontières et ownership** : garde sur206 headers privés, includes résolus,
   absence de cycles, réservations indépendantes de CBS, CBS indépendant des
   implémentations des consommateurs, contrat/domaines sans moteur transitif.
   Cinq fautes injectées sont correctement rejetées. Les six tests du sélecteur
   de développement passent également ; la garde est intégrée à CTest et aux
   scopes CBS/coordination/formations.
2. **CBS exact/borné fini** : scope `cbs-bounds` **17/17**, contrats d'optimalité, budgets,
   caches, domaines et consommateurs Studio historiques.
3. **Corpus extérieur et historique** : scope `cbs-scale` **20/20**, Recast Dungeon et
   Undulating, catalogues et routes fixes, mondes édités, deux directions.
4. **Consommateurs** : `coordination --publication` **37/37 natifs**, C/Java FFM,
   Javadoc et publication Maven locale ; `formation-routing` **4/4** rejoue les
   consommateurs Studio de routage/formation/CBS.

Le premier passage cbs-scale conserve ses19 réussites natives et l’échec de
la garde Python (TEMP du sandbox refusait les écritures imbriquées). Le rejeu
utilise TEMP/TMP sous build dans le workspace :20/20, aucune source ni seuil
modifié. Les rapports et leurs verdicts sont conservés sous `development/`.
Le manifeste [validation.json](validation.json) donne les commandes, effectifs
et sorties. Build Windows GCC13 Release strict réutilisé, Ground/Avoidance
activés, Vulkan désactivé ; JDK25. Aucun seuil ou avertissement n'est désactivé.

La garde est lexicale et privée : elle ne certifie pas la modularité du projet
entier. Les huit grands exacts historiquement refusés restent ouverts ; aucune
qualification mémoire/temps globale, desktop interactif ou autre plateforme
n'est revendiquée. Prochaine action : extraire la composition du scheduler et
comparer une référence minimale aux domaines optimisés avant nouveau guidage.
