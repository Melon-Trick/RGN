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
[Balch et Arkin, Behavior-Based Formation Control](https://sites.cc.gatech.edu/ai/robot-lab/tmr/formjour.pdf) ·
[Lewis et Tan, Virtual Structures](https://karhan-tan.github.io/Publications/KarHanTan1996Virtual.pdf) ·
[Reynolds, Leader Following](https://www.red3d.com/cwr/steer/LeaderFollow.html)

### P02 — Publier des cibles instantanées liées à la formation

Le centre calcule une seule moyenne des positions et des
vitesses observées de la liste explicite des membres. Les
indices strictement croissants appartiennent à une révision
de NeighborSource. La liste évite de rescanner les agents
extérieurs. Un centre vide ou une vitesse inconnue refuse
la cible cinématique. Prendre une vitesse inconnue pour
zéro déformerait la consigne de suivi.

L'hôte fournit le repère de la structure et les affectations.
Le repère, l'emplacement fixe ou la table d'affectations et
la demande partagent une révision de formation. Le monde
et l'instant restent des identifiants distincts. Une table
immuable alignée sur le snapshot résout une affectation
en O(1), sans recherche, et vérifie le corps attendu.
Un remaniement publie une nouvelle révision. Il ne modifie
aucune phase déjà admise.

Le calcul de décalage réutilise resolveSteeringOffset
avec la vitesse du repère et le terme de rotation. Les
trois cibles composent MAINTAIN_RANGE à distance préférée
nulle pour conserver le mouvement de la référence en
corrigeant l'écart. Le profil, ORCA et la préparation
physique gardent leurs limites. Contrairement à un offset
fixe dans le monde, le point suit la rotation. Le repère
piloté évite d'inventer une orientation quand les vitesses
des membres s'annulent. L'affectation globale et la
synchronisation d'une formation restent du ressort des
services de coordination.

Le centre utilise O(M) crédits pour M membres et O(1)
mémoire locale. Le résultat peut être partagé. Les cibles
fixes et affectées utilisent O(1) crédits et mémoire. Les
références P01 motivent respectivement le centre observé,
le repère de structure et l'approche décalée. Les modèles
physiques et l'évitement ont leurs propres coûts.

### Critères de fin

1. Définir le centre, les affectations, les repères et
   la portée des révisions avec quotas explicites.
2. Qualifier le décalage en translation et en rotation,
   les réaffectations et les entrées non cohérentes.
3. Observer l'approche sur support et en volume avec
   l'évitement et les reçus existants.
4. Documenter les ressources, limites et preuves et
   actualiser le catalogue.

### Validation

Les 28 tests ciblés passent sous Windows et Linux.
Les cinq nouveaux scénarios passent sous ASan/UBSan.
Les deux parcours mesurent neuf crédits de résolution
et treize pas physiques. Ils qualifient le changement
de direction après réaffectation, l'arrêt observé et
le refus sur obstacle. Le [résultat](docs/kernel.md#formation-reference)
décrit la portée de la qualification.

### Prochaine action

Commiter la formation qualifiée et passer au suivi
de file locale.
