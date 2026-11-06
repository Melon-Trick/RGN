# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25m — Orbite dans un repère mobile

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent
RELATIVE_ORBIT. Les orbites actuelles suivent un
centre fixe ou mobile avec une orientation du plan
exprimée dans le monde. Une cible peut aussi
entraîner la rotation du plan ou des axes de la
courbe. L'observation et l'autorité de mouvement
demeurent celles du builder commun.

### P01 — Distinguer la circulation relative du transport

Comparer le suivi d'une cible ponctuelle, la simple
rotation de la base orbitale et le transport rigide
de la vitesse locale. Tourner la base seule met à jour
la géométrie mais ne donne pas la vitesse du point
entraîné. Évaluer une observation de repère datée
et la composition de la vitesse du centre, du terme
angulaire lié au décalage du corps et de la
préférence relative. Préserver le partage avec
les orbites et le refus si la preuve physique échoue.

Lynch et Park décrivent la vitesse d'un repère
rigide et son changement de point de référence.
Kapitanyuk et ses coauteurs suivent une courbe
attachée à un repère mobile. Gonçalves et ses
coauteurs séparent la convergence, la circulation
et le mouvement de la courbe. Leurs modèles ne
certifient pas la dynamique hôte ou une extrapolation
de la pose au-delà de l'observation.
[Lynch et Park, Twists](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-2-twists-part-1-of-2/) ·
[Kapitanyuk et al., Moving Path Following](https://doi.org/10.1016/j.ifacol.2017.08.1340) ·
[Gonçalves et al., Navigation Along Time-Varying Curves](https://www.cpdee.ufmg.br/~gpereira/papers/tro2010.pdf)

### Critères de fin

1. Définir le centre, la base et les vitesses du
   repère avec epoch, unités et limites explicites.
2. Qualifier la translation et la rotation du repère,
   avec progression relative et sens mesurés.
3. Qualifier le passage sous la même autorité sur
   support et en volume dans les axes réalisables.
4. Vérifier observation périmée, incompatibilité
   physique et repli, puis actualiser le catalogue.

### Prochaine action

Auditer SteeringFrameObservation et les deux
champs orbitaux. Comparer les contributions sur
une cible en translation, en rotation, puis les deux.
