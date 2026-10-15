# Studio : fenêtre de départ explicite

Lot du **15 octobre 2026**, PLAN-001/EDIT-001/ARCH-001. Le noyau CBS reste
inchangé. Studio liait la cadence des départs au pas physique `float(1/60)` :
100 pas bornaient les attentes à **1,666666753590107 s**. Le SDK possède déjà
un réglage indépendant, public en C++, C et Java. Studio le transmet maintenant.

## Contrat et compatibilité

L’adaptateur pur `scene/reservation_settings.h`, partagé par codec, runner,
panneau et rapport, refuse les limites invalides et les durées maximales non
finies. Il ne quantifie pas les délais, n’alloue aucun scratch et n’élargit pas
la fenêtre. Le scheduler natif conserve sa quantification physique sans dépasser
ce plafond. La durée affichée/exportée est le maximum **configuré** ; le budget
de recherche reste distinct.

Le schéma 4 sauvegarde `reservations.delay_step_seconds`. Les scènes 1/2/3 sans ce
champ gardent exactement leur cadence historique ; leur sauvegarde l’explicite.
Les nouveaux documents et omissions du schéma 4 utilisent le défaut natif partagé
0,05 s. **La source du défaut de création Studio change** ; le défaut SDK, le
schéma partagé et les anciennes scènes ne sont pas relevés. Le nombre Studio
existant de 100 reste une dette antérieure, sans nouveau littéral au baseline 164.
La migration des permissions de vol 1/2 reste distincte des schémas 3/4.
Snapshots, import de rapport et sauvegarde conservent le choix utilisateur.

## Quatre catégories de validation

1. **Configuration et transport Studio** : défaut natif, omissions 1/2/3/4,
   sauvegarde migrée, choix 0,01/0,05/0,125 s et 80 pas, snapshot worker ; zéro,
   négatif, infini, NaN et débordement du produit refusés. Vingt replays dédiés :
   trois topologies, deux transformations, trois ordres, huit agents ;
   **18 arrivées et deux refus noPath attendus** sous fenêtres courtes.
   Les refus restent des échecs de navigation dans les rapports.
2. **Généralisation et sécurité** :108 simulations, quatre/huit/seize agents,
   passage/îlot/contre-flux, rotation/translation et ordre initial/inverse/mélangé.
   Contrôle indépendant des sphères balayées, terrain échantillonné et limites
   cinématiques :108/108 audits d’observations, y compris les captures immobiles
   des refus. Buts et rayons originaux conservés ; aucune garantie universelle
   ou qualification des corps inclinés/mixtes et de la physique hôte.
3. **Consommateurs historiques** : **110/110 tests Studio enregistrés**, plus
   `numeric-default-baseline`, donc111/111 sélectionnés, sans échec/skip ni délai
   modifié. Formations, Volume, budgets CBS, foules, mondes Recast édités et deux
   directions des corpus inclus dans les contrats existants ; catalogue 24 scènes.
   Desktop/headless Windows GCC 13 Release compilés, sans session GUI interactive.
   Le rejeu complet précède les seuls ajustements finaux d’includes directs ;
   sept contrats ciblés et la compilation desktop/headless sont rejoués ensuite.
4. **Architecture et analyse statique** : dix unités Clang 22 strictes, adaptateur
   de valeur dans la cible scene indépendante de Runner/GUI/Jolt ; conversion
   commune et ancienne construction `.delayStep(timeStep)` supprimée. Pas de
   nouvelle famille d’algorithme. SDK natif/C/Java et ABI 1.126 inchangés :
   FFM/publication et 21 comparatifs natifs restent les preuves datées du
   [lot précédent](../ground-arrival-subregions-20261015/README.md), pas de nouveaux
   résultats exécutés ici. Ses deux profils CPU restent la référence ; aucune
   optimisation CPU ni qualification globale des boucles revendiquée.

## Résultats physiques : configurations distinctes

Les deux matrices choisissent CBS borné, facteur 1,25, durée 1 s, mémoire 64 Mio,
limites expansions/nœuds automatiques ; préparation séparée du quota.
Pas de simulation inchangé 0,01666666753590107s.

| Configuration | Quatre agents | Huit agents | Seize agents | Total | Refus |
| --- | --- | --- | --- | --- | --- |
| Scènes3 historiques,100 × pas physique ≈1,67 s |18/18|15/18|7/18|40/54|11 noPath,3 timedOut|
| Scènes4 explicites,100 × 0,05 s =5 s |18/18|18/18|6/18|42/54|12 timedOut|

Trois îlots non tournés à huit agents aboutissent. Le passage à seize dans
l’ordre initial, auparavant réussi, atteint ici le budget avec la fenêtre
plus large ; il reste conservé. **Ce choix n’est pas une non-régression à
paramètres identiques ni une résolution de toutes les congestions.** Les 54
anciens résultats restent identiques sous leur ancienne configuration.

Témoin îlot/huit/ordre initial : ancien `noPath`,301 040 unités de travail et
4 324 120 octets de recherche ; choix5 s réussi,726 519 unités et4 568 632 octets.
Le premier mouvement le plus tardif apparaît à la frame 283, après environ 4,7 s
d’attente ; fin du groupe 20,133334 s. Le passage/seize passe de 2 128 à 9 928 nœuds
admis et finit au délai : une fenêtre plus grande peut agrandir la recherche.

![Fenêtres choisies, mêmes buts et budgets](arrival-window.png)

Traits : traces natives ; disques pleins : positions finales ; pointillés :
régions originales. Vert : arrivé, rouge : refus, orange : incomplet.
Axes communs en mètres. Référence1,67 s ; choix explicite5 s.

## Expériences rejetées et prochaine action

Six variantes natives privées ont été comparées aux neuf canoniques Linux,
avec mêmes budgets, buts et contrôles. Référence 6/9 ; cercle complet 6/9,
pression douce 6/9, exclusion dure 0/9, axe du flux 6/9, flux+cercle 5/9,
flux+ordre frontal 6/9. Aucun gain stable : elles ne sont pas intégrées.
Six essais de fenêtres 200/400 pas débloquent l’îlot à huit, mais pas les deux
autres cas à seize. Les 54 variantes privées et six essais de fenêtre sont
conservés avec sources, identités et rapports ; aucun algorithme livré ajouté.

Documentation primaire consultée pour distinguer les modèles de chemins,
d’attente et d’affectation :
[libMultiRobotPlanning](https://github.com/whoenig/libMultiRobotPlanning),
[Continuous-CBS](https://github.com/PathPlanning/Continuous-CBS),
[AOC-CBS](https://arxiv.org/abs/2608.08175),
[CBS-AA](https://arxiv.org/abs/2603.18866).
Aucun code externe importé ni garantie de ces modèles transférée au nôtre.

Prochaine action : profiler les refus à seize sous une configuration utilisateur
explicite et améliorer une cause partagée, puis reprendre capsules et blocages
réactifs historiques. PLAN-001/ARCH-001 restent ouverts ; les huit grands optimums
exacts ne sont pas remis dans les critères de livraison acceptés.

## Reproduction et preuves

`python tools/test/development.py --scope editor-reservation-timing` donne le
retour ciblé. `recipes/studio_complete.ps1` et sa policy rejouent les 110 Studio
sans modifier les délais ; `recipes/timing_matrix.py` recrée les matrices.
`recipes/lint.py` réutilise les flags du build Linux de référence.
Copier les recettes dans `build/ground-arrival-coverage-20261015/`, puis les lancer
depuis la racine du dépôt. Les essais natifs privés exigent les références Linux
persistantes indiquées dans `recipes/identity.json` ; le scope permanent Studio
utilise simplement l’arbre CMake configuré choisi par `development.py`.

[JUnit](studio-tests.xml), [qualification](studio-regression.json),
[matrice 108](matrix-summary.json), [replays 20](replay-summary.json),
[lint 10](lint-results.json), [archives SHA256/CRC/lecture JSON](artifacts.json).
Les archives contiennent les scènes, rapports natifs et recettes de ce lot ;
les autres contrats Studio sont attestés par JUnit et logs complets, sans
recopier tout le build. Les références natives et échecs historiques demeurent
dans leurs propriétaires. Aucun verdict de performance comparée nouveau.
