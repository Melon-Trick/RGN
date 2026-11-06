# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24z — Suivre un repère de formation révisé

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent des
déplacements de groupe composables et physiques.
FORMATION_CENTER suit le centre de la formation.
FORMATION_SLOT maintient un emplacement dans son repère.
SLOT_FOLLOW suit une affectation qui peut évoluer.
RGN dispose des repères cinématiques, de MOVE_VELOCITY,
des préférences de groupe et de l'autorité par reçus.
Le banc Paper attend toujours l'acceptation de l'EULA.

### P01 — Auditer le repère et l'affectation

Comparer un repère sur un leader, un centre calculé
depuis les membres observés et un repère de référence
explicitement piloté par l'hôte. Déterminer comment
lier le repère et les affectations à la même révision.
Séparer la sélection d'un emplacement du déplacement
jusqu'à lui. Examiner un centre vide, une vitesse
inconnue, un changement de repère ou d'affectation,
et les emplacements dont l'approche est bloquée.

Balch et Arkin comparent les références au leader et
au centre sur des virages et des obstacles. Lewis et
Tan décrivent les positions relatives d'une structure
virtuelle. Reynolds utilise une cible décalée et une
approche amortie pour suivre un leader. Ces références
motivent l'audit de la cible et du repère. Les limites
du corps et la coordination restent sous leurs
propriétaires existants.
[Balch et Arkin, Behavior-Based Formation Control](https://users.dimi.uniud.it/~antonio.dangelo/Robotica/2012/helper/00736776.pdf) ·
[Lewis et Tan, Virtual Structures](https://karhan-tan.github.io/Publications/KarHanTan1996Virtual.pdf) ·
[Reynolds, Leader Following](https://www.red3d.com/cwr/steer/LeaderFollow.html)

### Critères de fin

1. Définir le centre, les affectations, les repères et
   la portée des révisions avec quotas explicites.
2. Qualifier le décalage en translation et en rotation,
   les réaffectations et les entrées non cohérentes.
3. Observer l'approche sur support et en volume avec
   l'évitement et les reçus existants.
4. Documenter les ressources, limites et preuves et
   actualiser le catalogue.

### Prochaine action

Examiner la composition de resolveSteeringOffset,
du voisinage observé et du suivi physique avant de
choisir la forme des entrées.
