# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25h — Réguler l'attitude et la vitesse angulaire

### Contexte et exigences

U03, U04, U06, U19, U20 et U21 demandent une
orientation composable avec la translation et les
capacités hôtes. ALIGN_ORIENTATION vise une attitude
fixe. MATCH_ORIENTATION suit l'attitude et la
rotation d'une cible observée. MATCH_ANGULAR_VELOCITY
suit une vitesse angulaire sans viser une pose.
Le noyau dispose de match-attitude, de la régulation
angulaire et du balayage de corps orienté.

### P01 — Séparer erreur d'attitude, taux et actuation

Auditer les contrats de cap et d'attitude, les
repères et le contrôle du corps à l'admission.
Comparer l'erreur de cap projetée, l'erreur de
rotation sur SO(3) et une consigne de taux seule.
Identifier la donnée nécessaire au demi-tour et
les capacités hôtes de lacet, roulis et rotation
spatiale. Éviter une deuxième régulation angulaire.

Grassia décrit le lien entre axe-angle et rotation.
Lee distingue le suivi d'attitude du suivi de taux.
Mahony, Hamel et Pflimlin séparent estimation
d'attitude et mesures gyroscopiques. Ces sources
motivent la séparation des observations, de la
préférence et de la réalisation du mouvement.
[Grassia, Exponential Map](https://doi.org/10.1080/10867651.1998.10487493) ·
[Lee, Attitude Tracking on SO(3)](https://arxiv.org/abs/1010.1725) ·
[Mahony et al., Complementary Filters on SO(3)](https://doi.org/10.1109/TAC.2008.923738)

### Critères de fin

1. Qualifier les trois intentions avec des consignes
   datées et la régulation angulaire existante.
2. Vérifier l'alignement fixe, une cible tournante
   et un taux indépendant de la pose.
3. Observer les mouvements permis sous la même
   autorité et le refus d'un axe ou d'un balayage
   incompatible avec le corps.
4. Documenter les limites, les mesures et les
   entrées du catalogue.

### Prochaine action

Auditer match-attitude et les observations de cap
pour choisir les données minimales de chaque mode.
