# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **19/22**, objectif actif.

## Tâche courante — T174 — Qualification physique en 2D, 2,5D et 3D

### P03 — Vérifier les capacités physiques aux jonctions d'hôtes

#### Contexte

U03, U07, U19–U22 et D07. Les mêmes propriétaires assurent la préparation,
l'admission et les reçus en plan, sur relief et en volume. La
[matrice T148](docs/build.md#dimensional-qualification) couvre les
dimensions et les raccords initiaux. Le
[repère Volume oblique](docs/kernel.md#oblique-movement-ports) conserve
les observations aux ports. Le [corps sur un axe oblique](docs/kernel.md#oblique-body-attitude)
est contrôlé en Volume avec séparation entre pose candidate et reçu physique.
L'hôte Studio accepte des profils orientés par domaine. Sa validation de
profil refuse la combinaison avec le parcours mixte.

#### Décision, alternatives et limites

Éprouver les profils et les jonctions Studio avec les bancs Windows et
Linux existants. Utiliser les positions, vitesses, appuis et identités
d'autorité réellement observés. Le noyau transporte l'état hôte opaque
avec ses valeurs géométriques. Le modèle et le validateur de l'hôte
possèdent sa sémantique d'orientation et ses capacités aux jonctions.

Ajouter au parcours mixte natif un état de pose hôte explicite et une
validation liée au corps qu'il représente. Comparer les deux ports
observés et le rejet d'une pose hors capacité ou bloquée. Traiter
séparément le support du repère et la capacité d'actionner le corps.
Déduire une pose des coordonnées du port masquerait un contrat manquant.
Autoriser un profil Studio mixte et orienté sans actes et validations
compatibles ferait accepter un parcours que son hôte ne sait pas réaliser.

[LaValle, géométrie et transformations du corps](https://lavalle.pl/planning/ch3.pdf),
[ROS REP 103, repères et rotations](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst),
[FCL, validation continue](https://github.com/flexible-collision-library/fcl).

#### Validation et prochaine action

Rejouer les cinq [témoins Studio](tools/test/DEVELOPMENT.md) puis ajouter
un témoin ciblé au parcours Ground–Volume–Ground qui garde l'état hôte
aux deux jonctions. Relever les reçus, les refus et la restitution des
propriétaires sous limites constantes. Les profils non exécutables dans
un hôte doivent être refusés avant commande.

Clôturer T174 lorsque les configurations 2D, 2,5D et 3D et les transitions
acceptées sont vérifiées dans leurs modèles hôtes, avec la portée et les
refus explicites. Conserver les preuves dans docs/ avant d'ouvrir la
qualification du steering.
