# Sampling : conserver les spans positifs à petite échelle

Base `5458edec`, KIN-001/ARCH-001/REG-002. La sonde Windows construit 1 440
trajectoires valides, mais l'ancien sampler perd **4 320 lectures par span et
4 320 lectures par distance**. Les six petites échelles concernées ne sont pas
des intervalles nuls. Après correction, aucune de ces lectures ne manque.

## Cause et contrat

Le sampler appliquait le même epsilon absolu à trois quantités différentes :
intervalle de distance, longueur totale et carré d'une dérivée. Une petite courbe
pouvait perdre sa direction, son interpolation ou sa progression normalisée ;
sa courbure devenait zéro sous un autre cutoff de vitesse.

Le propriétaire existant `navigation_trajectory_sampling.cpp` partage toujours
les lectures complètes et de position. Il interpole tout intervalle strictement
positif ; seuls deux cumuls égaux n'ont pas de dénominateur. Il normalise une
dérivée non nulle et utilise la corde seulement si la direction est exactement
nulle. Les normes carrées subnormales/débordées passent par `hypot` en double ;
les cas ordinaires gardent leur arithmétique float. La petite dérivée conserve
aussi sa courbure via un calcul en double, au lieu d'un zéro imposé par cutoff.

Ce sont des calculs purs sur le Candidate déjà certifié/admis, sans mutation,
nouveau mode, événement ou autorité. Intent, Certificate, Admission et
ExecutionAuthority conservent leurs propriétaires. Aucun changement de réglage,
défaut, quota, ABI, certificat de collision ou algorithme de fitting. La recherche
reste O(log A) pour A échantillons d'arc ; calcul différentiel O(1) et stockage
auxiliaire O(1), sans allocation ni callback. Aucun gain CPU ou asymptotique promis.

## Cinq catégories ciblées

1. **Régression rouge puis verte.** 1 440 variantes permanentes par OS : douze
   modes, dix échelles de 1 à 2⁻⁷⁰, trois axes, deux sens et deux origines
   proportionnelles. Cinq fractions par courbe : présence, position représentable
   exacte, tangente orientée et progression normalisée. Lectures complètes et de
   position concordent. Le contrat initial échoue sur le SDK précédent.
2. **Dérivées indépendantes.** Trente courbes Hermite par OS, dix échelles/trois
   orientations. Pour le premier span `x=t, y=(t³−t²)/2`, la formule analytique
   vérifie direction et courbure à t=1/2 ; la petite courbure n'est pas simplement
   remplacée par zéro. Rejeu Linux avec l'ancien seul objet de sampling avant
   le même SDK : **6/30→30/30**. Il s'agit de propriétés géométriques, pas de jerk
   physique ni de continuité universelle.
3. **Consommateurs directs.** Six contrats passent par OS : trajectory-position,
   trajectory-shape, ground-trajectory, motion-route, movement-controller et
   ground-motion-corpus. Windows final rejoue seulement les deux contrats centraux
   après formatage. Le corpus sélectionné couvre Dungeon, douze paires, édition
   et deux sens sous son contrat cinématique ; aucun contact Jolt déduit.
4. **Préservation et revue.** Les **360 courbes / 149 040 champs flottants** du
   comparatif Linux sont identiques au bit près. Même SDK, observateur et outillage,
   seul l'ancien objet du sampler sert de référence ; aucun second SDK copié.
   Deux unités strictes Clang 22 passent, dont le test incluant le header modifié.
   L'échec initial de compilation pour promotions double implicites est conservé ;
   casts explicites corrigés, aucun garde supprimé.
5. **Mémoire et coût.** Memcheck du contrat trajectory-position : **57 669
   allocations/libérations**, 7 389 280 octets cumulés, zéro erreur/fuite. Seul
   benchmark trajectory : huit triplets, +10 % et jitter 5 ms inchangés ; médianes
   référence **66,901 ms**, candidat **66,949 ms**, limite **73,591 ms**, contrôle
   stable. Même objet de workload, contrats absolus passants. Ces mesures ne
   prouvent ni gain CPU général ni performance des autres benchmarks.

![Lectures et différentielles](qualification.png)

Orange : ancienne implémentation ; bleu : correction. À gauche, deux types de
lectures manquantes parmi 7 200 tentatives chacun ; à droite, contrats analytiques
passants sur trente, mêmes axes avant/après.

## Limites, reproduction et stockage

La qualification couvre des spans représentables jusqu'à 2⁻⁷⁰, sans établir la
validité du fitting pour toute entrée float, sous-flux, débordement ou différence
non représentable. Les cusps gardent leur repli sur la corde : ce n'est pas une
preuve G1. La sanitation héritée de courbure non finie reste inchangée. Actions,
providers, perturbations, jerk et exécution physique restent ouverts ; le point
global de continuité n'est pas coché. Aucun Java/Studio/CBS ni test sans rapport
rejoué. `remaining` reste **123/222**, 99 ouverts.

`evidence.zip` retient les sources avant/après, l'ancien objet seul, commandes,
identités, échecs et sorties. `qualification.json` indexe la portée ; exécuter
`python test/benchmarks/reports/trajectory-small-span-20261027/verify.py --check-source`.
Les scopes privés de développement et drivers Linux sont archivés. Les fichiers
temporaires WSL terminés sont copiés avant sortie ; aucune nouvelle copie SDK.
Le reçu `cleanup.json` décrit le retrait après vérification des seules copies
temporaires appartenant au lot ; aucune allocation NTFS/VHD déduite.
Les deux scratchs clos perdent 11 351 458 octets logiques après comparaison des
copies à leurs archives ; seuls leurs pointeurs de reprise restent sur place.
Le scratch de ce lot atteint 5 216 739 octets avant retrait, au-delà des 1,5 Mo
estimés ; les tables avant/après expliquent cette borne observée. Les sources et
recettes nécessaires à un rejeu sont récupérables dans l'archive, sans restaurer
un second SDK.
