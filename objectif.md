# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25i — Avancer ou reculer en gardant le regard

### Contexte et exigences

U02, U03, U04, U06, U19 et U20 demandent des
préférences de translation et d'orientation
composables sous les capacités de l'hôte.
KEEP_FACING conserve le regard pendant un
déplacement. BACKPEDAL demande une marche arrière
en gardant une cible en vue. APPROACH_FACING et
RETREAT_FACING modifient la distance à la cible
tout en gardant le regard. Le noyau dispose de
FACE_TARGET, de consignes de translation et du
suivi orienté avec balayage du corps.

### P01 — Séparer regard, déplacement relatif et locomotion

Comparer le regard attaché à la direction du
mouvement, une cible de regard indépendante et
une préférence radiale signée. Identifier les
observations exactes du corps et de la cible,
le comportement près d'une cible coïncidente
et les contraintes de recul. Examiner les
changements de mode à une frontière observée.

Reynolds distingue steering et locomotion et
décrit leur composition. LaValle formalise les
mouvements compatibles avec les contraintes
différentielles. Grasso et ses coauteurs
mesurent les différences entre marche avant
et arrière. Ces références motivent un contrôle
séparé de la direction, du regard et des
capacités hôtes.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[LaValle, Differential Models](https://lavalle.pl/planning/ch13.pdf) ·
[Grasso et al., Forward and Backward Locomotion](https://journals.physiology.org/doi/full/10.1152/jn.1998.80.4.1868)

### Critères de fin

1. Définir les compositions minimales avec
   cible datée, paramètres et refus explicites.
2. Qualifier approche, retrait et recul en
   conservant le regard dans les axes permis.
3. Qualifier le regard pendant une translation
   indépendante et le repli sous la même autorité.
4. Vérifier les refus physiques et actualiser
   le catalogue avec les limites mesurées.

### Prochaine action

Auditer FACE_TARGET, les préférences radiales et
le raccord de l'orientation indépendante à la
préparation d'une phase locale.
