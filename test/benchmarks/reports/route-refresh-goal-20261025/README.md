# Le rafraîchissement conserve le but et la jonction validée

Sous REG-002/ARCH-001, le 25 octobre 2026. Dans le chemin de réutilisation locale,
`NavigationDynamicReplanner` écrasait la première position du suffixe par la pose
observée. Si cette position était le dernier waypoint, le but disparaissait ;
à un virage, la connexion vérifiée était remplacée par une corde non vérifiée.
Le candidat conserve désormais le suffixe entier et ajoute le départ observé
si nécessaire. Le post-traitement existant peut ensuite simplifier une connexion sûre.

Le contrat public existant reste propriétaire : intention/route et options en
entrée, candidat privé, certificat géométrique depuis la pose observée, admission
et autorité physique inchangées chez les consommateurs. Aucun Engine, registre,
événement global ou algorithme Java ajouté. Le port C conserve son propriétaire
et sa frontière d'exception. Les corridors/actions restent refusés par cette
opération mono-Volume ; ce correctif ne réalise pas un retarget de destination.
ABI 1.139, schéma, défauts et budgets inchangés.

Le coût reste linéaire en nombre de points pour copie/effacement/insertion ;
une réallocation peut retenir une capacité linéaire supplémentaire. Les coûts
géométriques du post-traitement restent séparés. Ce lot corrige le résultat,
sans revendiquer une optimisation CPU ou mémoire.

## Cinq catégories qualifiées

1. **Contrat natif** : 144 variantes terminales et 24 virages, axes/miroirs,
   corps ponctuels ou de rayon 0,125, raccourcis actifs/inactifs, routes singleton,
   positions intermédiaires et déjà arrivées. L'ancien SDK échoue sur 96 buts
   encore pendants et 24 virages ; le correctif passe les 168 variantes par OS.
   Les prémisses géométriques des virages sont vérifiées indépendamment.
2. **Ports et consommateurs** : douze nouveaux cas C et douze Java par OS,
   route source inchangée, statuts/compteurs et anciens refus conservés.
   Huit contrats natifs puis huit finaux, Gradle check/FFM et publication passent
   sous Windows/Linux. Le dernier ajout d'import direct C++ est couvert par le
   rejeu final. Les sources Java utilisent uniquement des noms simples importés.
3. **Terrains externes** : 384 comparaisons historiques Recast par OS,
   LPA*/D* Lite, champs actifs/inactifs, mondes édités et aller/retour, passent.
   Un même objet client est lié aux SDK original/corrigé : 96 requêtes par OS,
   92 routes réalisables dont 44 dungeon et 48 undulating. Les 92 buts perdus
   deviennent 92 buts conservés, sans recherche pendant le rafraîchissement.
   Les quatre refus de recherche dungeon restent identiques.
4. **Analyse et mémoire** : trois fichiers stricts sans diagnostic ; Memcheck
   complet des suites C++/C, 938 086 allocations/libérations, zéro erreur/fuite.
   L'import manquant, les fixtures de virage initialement invalides et les
   premières compilations refusées du client restent dans les preuves.
5. **Non-régression mesurée** : 21 contrats historiques Linux passent ; 19 des
   20 exécutables communs sont identiques après relien des mêmes objets.
   Seul navigation-pipeline change. Un échauffement et huit triplets alternés
   référence/candidat/contrôle passent, 15 métriques vérifiées : médianes
   445,109→457,780 ms sous 489,620 ms, contrôles stables, aucun gain revendiqué.
   Le lancement erroné d'un argument CMake singulier est exclu du décompte ;
   le vrai 21e contrat `--link-publication` est exécuté séparément.

Le catalogue Lab complet est également reconstruit/rejoué avec **ce seul
correctif natif**, observation d'origine conservée : **11/13 par OS**, contre
10/13 dans le lot initial. Les douze destinations sont atteintes. Le refus
dynamic-interception disparaît (zéro replan refusé, maximum cinq) ; les deux
clearances megalabyrinth/narrow-tunnel restent refusées, sans nouveau cas perdu.
`lab-control.zip` conserve ces sorties et `control-producers.zip` les builds.
Le correctif d'observation reste un lot indépendant.

![Mesures natives et derniers segments, mêmes échelles](refresh.png)

Les barres comptent les pertes de but ; la croix rouge montre l'arrêt ancien,
la ligne verte le segment conservé et l'étoile le but. Origine des projections :
pose observée. Les sorties Windows/Linux concordent sur ces mesures.

```text
python test/benchmarks/reports/route-refresh-goal-20261025/verify.py
python test/benchmarks/reports/route-refresh-goal-20261025/verify.py --check-source
```

`evidence.zip` conserve les commandes, logs, échecs, sources et CSV, avec chaque
membre vérifié. `render.py` est le producteur figé de l'image générée depuis
`tools/visualization`, sans nouveau consommateur permanent à maintenir.
Les qualifications statiques globales antérieures restent datées : ce lot est
ciblé. Les grands refus Ground/CBS et l'observation physique Lab restent séparés ;
aucune qualification universelle ni clôture de ticket global n'est déduite.

Après vérification, 140 398 896 octets Windows et 19 775 266 octets Linux logiques
sont retirés : SDK de comparaison clos, clients reconstructibles, sorties et
miroirs bruts. Onze scratchs `/tmp` sont bornés et contrôlés contre les processus.
Les diagnostics non recopiés initialement sont conservés dans
`retention-supplement.zip`. Deux exécutables Lab natifs corrigés (7 918 263 octets)
remplacent les anciennes références pour le lot d'observation suivant ; les
SDK configurés restent en place. Les reçus n'impliquent aucune réduction du VHD.
