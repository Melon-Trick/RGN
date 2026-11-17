# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **19/22**, objectif actif.

## Tâche courante — T174 — Qualification physique en 2D, 2,5D et 3D

### P01 — Vérifier les changements de repère et les transitions

#### Contexte

U03, U07, U19–U22 et D07. Les mêmes propriétaires assurent la préparation,
l'admission et les reçus en plan, sur relief et en volume. La
[matrice T148](docs/build.md#dimensional-qualification) couvre déjà le plan,
les paliers et rampes, le vol et des jonctions mixtes. Le point dimensionnel
reste ouvert pour les orientations générales et les jonctions dans les
hôtes cibles. Un repère de géométrie et la pose d'un corps ont des rôles
distincts. Un raccord doit conserver la position, la vitesse et les
capacités à partir des observations de l'hôte.

#### Décision, alternatives et limites

Partir des bancs natifs qui changent une variable observable à la fois.
Comparer ancres, transitions, état physique et reçu final avec leurs
oracles existants. Un test de changement de repère garde le même trajet
physique et transforme les valeurs de l'hôte selon le contrat déclaré.
Le banc mixte conserve la validation des ports et des phases sous une
autorité. Les canaux de cap et de pose restent ceux du modèle hôte.

Exécuter toutes les cartes et tous les hôtes mélangerait les effets des
repères, des corps et des paramètres physiques. Un test qui compare
seulement les points du chemin manquerait une erreur d'appui ou de vitesse
à un port. La qualification exige des variantes positives et des refus
avant effet pour les capacités étudiées. Les sources servent à vérifier
les représentations et les raccords. Les valeurs et oracles viennent
des bancs RGN.

[LaValle, espace de configurations](https://lavalle.pl/planning/ch4.pdf),
[ROS REP 103, repères et rotations](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst),
[Detour, extrémités de liaison](https://recastnav.com/structdtOffMeshConnection.html).

#### Validation et prochaine action

Relier les cinq [témoins ciblés](tools/test/DEVELOPMENT.md) à la matrice
T148. Les cinq passent sous Windows et Linux x64. Le trajet non cardinal
existant tourne le repère Volume autour de Y, tandis que le quaternion
sur un axe oblique n'est vérifié que par un oracle de coordonnées. Ajouter
un trajet Ground–Volume–Ground avec ce repère oblique et vérifier les
positions, les vitesses et les reçus aux deux ports. Les ancres et vecteurs
locaux devront être dérivés indépendamment de la conversion testée.
Vérifier ensuite la portée des validateurs pour un corps orienté. Les
refus de repère, de couverture et de capacités doivent conserver leurs
diagnostics et bloquer les effets.

Clôturer T174 lorsque les configurations 2D, 2,5D et 3D et les transitions
acceptées sont vérifiées dans leurs modèles hôtes, avec la portée et les
refus explicites. Conserver les preuves dans docs/ avant d'ouvrir la
qualification du steering.
