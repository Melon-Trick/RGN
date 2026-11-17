# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **20/22**, objectif actif.

## Tâche courante — T175 — Qualification du steering composable

### P01 — Vérifier les contrats des compositions et les limites du catalogue

#### Contexte

U06, U07, U16, U19 et U25. Le [catalogue](docs/steering_coverage.csv) recense
les 126 intentions du [document utilisateur](docs/edgn/steering.txt). Les IDs
et noms correspondent à la référence. L'état du catalogue compte 31 entrées
natives, 67 composées et 28 responsabilités hôtes. Ces statuts décrivent la
répartition des responsabilités. Ils n'établissent ni la réalisation physique
du comportement ni la compatibilité de toutes les combinaisons.

#### Décision, alternatives et limites

Prendre les contrats exécutables et leurs cas d'échec comme preuves de
compatibilité. Vérifier les axes de translation et d'orientation, les
pondérations, les gardes avec données hôtes et la continuité du mouvement
admis sous les quotas du profil. Conserver les préférences dans le registre
et le contrôle du corps dans l'admission. Les tactiques du jeu restent dans
l'application et les compositions réutilisent leurs primitives. Une factory
par intention multiplierait les chemins publics sans apporter de preuve
sur les axes, l'actionneur ou les collisions. Une trace de préférence seule
ne permettrait pas de qualifier le mouvement réel. La réciprocité et les
garanties des groupes restent dans le point multi-agent.

[Reynolds, combinaison et locomotion](https://www.red3d.com/cwr/steer/gdc99/),
[Arkin, composition des schémas moteurs](https://sites.cc.gatech.edu/ai/robot-lab/online-publications/ieee/motor89.pdf),
[Van den Berg et al., vitesse préférée et vitesses admissibles](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf).

#### Validation et prochaine action

Les cinq contrats de recette et les cinq contrats d'exécution physique
ciblés passent sur Windows et Linux. Le banc de forces reproduit deux
inversions de vitesse au sol et trois en volume pour PURSUE. La distance
finale est respectivement de 0,9166 et 0,1371 après huit secondes. La
préférence appelle SEEK sur la position prédite, à vitesse maximale
tant que l'écart est non nul. Le contrat du banc vérifie la réduction
de distance. Il permet encore les inversions.

Le [rejeu des traces](docs/kernel.md#steering-realization) distingue la
poursuite d'une cible prédite et le maintien d'une distance ou d'une
bande. Dans ce banc, les régulations annulent presque la vitesse relative
à la cible au dernier reçu. Vérifier le passage de la poursuite au suivi
via les gardes du DSL et les mêmes paramètres de profil. Établir les
conditions de transition, la continuité et le comportement sur une cible
périmée avec les propriétaires existants. Documenter les compositions
compatibles et leurs limites dans les pages existantes.

### P02 — Garde de distance sur une observation courante

La sélection actuelle observe uniquement l'appui et la vitesse du corps.
Ajouter un seuil de distance inclusif dans les mêmes conditions. Une
requête peut fournir la position courante de référence, dans le repère
et à l'instant de l'évaluation. Le noyau contrôle cette époque avant
de lire la distance. Une référence absente, périmée ou non représentable
refuse un prédicat effectivement visité, sans essayer une autre branche.

La sélection calcule au plus une distance et ne consulte aucune branche
inactive. La référence de décision est indépendante de la cible d'une
recette, qui peut porter sa propre prédiction. Lire une cible dans la
première composition casserait la sélection à acquisition tardive.
Extrapoler pendant la garde introduirait un second réglage de prédiction.
Un arbre statique ne mémorise pas le dernier mode. Le cas de rebonds au
seuil relève d'une tactique avec état explicite si les traces le motivent.

[Henzinger, prédicats des transitions](https://www2.eecs.berkeley.edu/Pubs/TechRpts/1996/Archive/ERL-96-28.pdf),
[ROS tf2, requêtes par repère et temps](https://index.ros.org/p/tf2/),
[Reynolds, sélection des comportements](https://www.red3d.com/cwr/steer/gdc99/).

Windows et Linux passent les cinq catégories de sélection et les cinq
catégories physiques ciblées. Après les huit phases de suivi, la vitesse
relative finale est de 0,012344 et la consigne de distance de 2 est
atteinte à 0,006588 près sous la même autorité. Le refus sur référence
périmée conserve cette autorité jusqu'au reçu d'arrêt.
[Contrat et mesures natifs](docs/kernel.md#steering-distance-guard).

La [projection Java](docs/build.md#java-steering-distance-guard) passe
ses trois contrats ciblés et le contrôle des exports JNI sur les deux
plateformes. Les limites exactes comptent la nouvelle valeur logique.

### P03 — Qualifier les compositions compatibles par famille

L'inventaire relu contient les 126 IDs et les 98 liens de preuve du
catalogue. Le lien `RETURN_HOME` pointe désormais vers le banc Studio
de retour. Les 28 intentions hôtes s'appuient sur des contrats de
navigation ou de mouvement à sélectionner par l'application.

Vérifier les combinaisons selon leur rôle exécutable dans le registre,
le builder et l'admission. Comparer les bases de translation, les
corrections normales et tangentielles, l'orientation et le mode
passif. La préparation vérifie ensuite la capacité de l'actionneur
et le balayage du corps. Une matrice par rôle permet de traiter le
catalogue extensible. Une matrice de toutes les paires de noms ne
décrirait ni les données requises ni les limites de l'hôte.

Rejouer des représentants positifs et refusés des rôles de composition
et des phases admises. Rapprocher les résultats des preuves des huit
familles et corriger les écarts dans les entrées ou leur documentation.
