# Premier palier CBS borné — 13 octobre 2026

**8/8 catalogues et 192/192 arrivées vérifiés**, sur le noyau natif `6255f704`.
Politique explicitement choisie dans les fixtures : `bounded_arrival`, facteur
maximal 1,25 sur le catalogue fini fourni, budget `time_and_memory`, durée de
recherche 1 s, mémoire de recherche 64 Mio. Aucun défaut public ni seuil de test
historique n'a changé. Préparation des routes exclue de cette échéance coopérative.

| Catalogue (False : sol ; True : volume) | Arrivées | CBS ms | Travail | Pic recherche Mio | Clairance balayée min m |
|---|---:|---:|---:|---:|---:|
| False | 24 | 31.976 | 492,970 | 5.548 | 0.701819 |
| False-mixed | 24 | 16.995 | 282,745 | 5.913 | 0.602597 |
| False-order | 24 | 22.873 | 357,881 | 5.454 | 0.701819 |
| False-transform | 24 | 23.935 | 368,018 | 5.387 | 0.700172 |
| True | 24 | 28.221 | 442,527 | 5.510 | 0.704315 |
| True-mixed | 24 | 22.540 | 368,570 | 5.951 | 0.644472 |
| True-order | 24 | 31.006 | 498,759 | 5.554 | 0.710812 |
| True-transform | 24 | 31.358 | 500,093 | 5.553 | 0.710805 |

Cinq catégories vérifiées :

1. Configuration : les sept champs CBS consommés correspondent exactement aux
   champs authored ; durée/mémoire actives, caps fixes de travail/nœuds désactivés.
2. Domaines et variantes : sol/volume, standard/mixte, permutation et transformation
   des huit catalogues historiques ; mêmes topologies et 24 acteurs par entrée.
3. Exécution : 1 800 pas, extrémités atteintes, samples finis, vitesses/accélérations/
   jerk et enveloppes sphère/capsule des fixtures contrôlés par l'oracle partagé.
4. Sécurité et ressources : collision continue balayée indépendante ; status CBS 0,
   pics PMR sous 64 Mio, mesures de frontière CBS toutes sous 1 s.
5. Traçabilité : entrées originales identifiées par SHA, entrées effectivement
   consommées et rapports complets conservés, producteurs, journaux, ZIP relu
   intégralement avec CRC et SHA-256. Image issue des trajectoires natives inspectée.

Runner immutable : `/home/riege/rgn-cbs-normal-step-20261013/candidate-report`,
SHA-256 `0379ced5978f8c55fac1a39cb1750872b7275c380494d5f619acfc8f46f4ec0c`. GCC 13.3, WSL Ubuntu.
Commande : `wsl -d Ubuntu -- python3 /mnt/c/Users/riege/Documents/perso/MelonTrick/BeyondTheStars/build/cbs-realistic-goal-20261013/campaign.py`.
Le runner ajoute seulement une mesure de frontière ; les vérifications sont celles
de `formation_routing.replay` et `crowd_audit.audit`, archivées avec les résultats.
Code de sortie runner 3 signifie ici `physics=not_simulated` : exécution native des
trajectoires et oracle balayé Python validés, aucune qualification d'un moteur
physique externe ni d'un lancement interactif Studio. Aucun timing comparatif
annoncé ; ce lot qualifie la politique et les arrivées.

Les huit optimums exacts restent ouverts. Cette campagne finie ne garantit pas
toute scène, un optimum global hors catalogue, un temps réel strict, ni 64 Mio
pour tout le processus. PLAN-001/ARCH-001 restent ouverts. Prochaine action :
mesurer un nouveau gain spatial sous contrôle, avec contrats et rejeux historiques.

![Trajectoires et vitesses observées](arrivals.png)

Lignes : trajectoires ; ronds : départs ; étoiles : places atteintes ; gris :
terrain. Quatre couleurs réutilisées pour les 24 acteurs de chaque domaine.
[Rapports, entrées, producteurs et manifeste](evidence.zip).
