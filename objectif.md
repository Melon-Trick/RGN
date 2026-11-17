# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md) selon
[l'organisation](docs/architecture.md) et les [contrats](docs/navigation.md).
[Backlog global](remaining.md) **19/22**, objectif actif.

## Tâche courante — T174 — Qualification physique en 2D, 2,5D et 3D

### P02 — Vérifier un corps en rotation autour d'un axe oblique

#### Contexte

U03, U07, U19–U22 et D07. Les mêmes propriétaires assurent la préparation,
l'admission et les reçus en plan, sur relief et en volume. La
[matrice T148](docs/build.md#dimensional-qualification) couvre déjà le plan,
les paliers et rampes, le vol et des jonctions mixtes. Un
[trajet avec repère Volume oblique](docs/kernel.md#oblique-movement-ports)
conserve les observations aux ports. La pose d'un corps a son propre
contrat. Le [banc d'attitude](docs/kernel.md#relative-pose-steering)
exerce une rotation du corps autour d'un axe cardinal.

#### Décision, alternatives et limites

Étendre le banc de locomotion angulaire avec un axe oblique unitaire et
un bras perpendiculaire. L'hôte continue de porter sa loi de mouvement,
ses limites de vitesse et d'accélération et la validation du corps.
Comparer la commande et la pose observée aux valeurs attendues du modèle.
Une paroi doit intercepter l'extrémité du corps à l'intérieur de la phase
alors que les deux poses extrêmes la dégagent. Une seconde exécution
élargit le dégagement et vérifie le reçu final.

Changer le repère de tout le banc conserverait un mouvement cardinal dans
le repère physique de référence et laisserait la représentation de
l'attitude moins exercée. Tester seulement le centre ou les poses
extrêmes manquerait un contact en cours de rotation. Ce banc garantit
une trajectoire angulaire autour d'un axe choisi par l'hôte. Les
rotations à axe variable, les corps d'autres hôtes et leurs transitions
gardent leurs preuves physiques à établir.

[Lynch et Park, rotation autour d'un axe](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-2-3-exponential-coordinates-of-rotation-part-2-of-2/),
[Lee et al., position et attitude en SE(3)](https://arxiv.org/abs/1003.2005),
[FCL, collision continue](https://github.com/flexible-collision-library/fcl).

#### Validation et prochaine action

Cibler les [tests d'attitude et de pose](tools/test/DEVELOPMENT.md) des
bancs existants. Vérifier le suivi en Volume, le refus d'une rotation
hors de la capacité Ground, le balayage continu en Volume et l'arrivée
sur observation. Relever l'erreur de position et d'attitude, les
diagnostics et le nombre d'effets. Vérifier ensuite l'orientation
déclarée du corps aux jonctions entre providers et les limites des hôtes.

Clôturer T174 lorsque les configurations 2D, 2,5D et 3D et les transitions
acceptées sont vérifiées dans leurs modèles hôtes, avec la portée et les
refus explicites. Conserver les preuves dans docs/ avant d'ouvrir la
qualification du steering.
