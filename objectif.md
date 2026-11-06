# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25p — Rendez-vous avec une cible mobile

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent
RENDEZVOUS. INTERCEPT propose une rencontre de
positions. LEAD_TARGET fournit la position et la
vitesse prévues sur une fenêtre bornée. Le
rendez-vous doit aussi réduire l'écart de
vitesse pour poursuivre ensemble sous la même
autorité et les limites hôtes.

### P01 — Séparer cible terminale et correction relative

Comparer l'arrivée au point prévu, la régulation
dans le repère de la cible avec sa vitesse en
avance, et un plan complet sous contraintes
d'accélération. Un point seul peut être atteint
avec une vitesse incompatible. Un plan complet
dépend du modèle de locomotion et de l'admission
hôte. Évaluer une consigne de convergence vers
l'état prévu qui réutilise les observations, les
limites de vitesse et le balayage.

Kunwar et Benhabib définissent le rendez-vous par
la concordance de position et de vitesse.
Reynolds distingue l'arrivée et l'alignement de
vitesse dans les préférences de steering.
LaValle décrit la planification dans l'espace
des positions et vitesses avec contraintes
d'accélération. Les hypothèses de ces modèles
délimitent ce que le banc peut qualifier.
[Kunwar et Benhabib, Rendezvous Guidance](https://doi.org/10.1109/TSMCB.2006.877792) ·
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[LaValle, Planning Under Differential Constraints](https://lavalle.pl/planning/ch14.pdf)

### Critères de fin

1. Définir l'état prévu, les deux écarts et les
   limites de convergence avec unités explicites.
2. Qualifier la réduction d'écart et l'alignement
   de vitesse, y compris à position coïncidente.
3. Observer un rapprochement puis un déplacement
   commun en Ground et Volume sous admission hôte.
4. Vérifier limites de capacité, expiration et
   repli, puis actualiser le catalogue.

### Prochaine action

Auditer la régulation de distance, le suivi
de vitesse et la prévision accélérée. Définir
la composition et son périmètre physique.
