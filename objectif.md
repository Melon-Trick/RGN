# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25o — Avance sur cible accélérée

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent
LEAD_TARGET avec une prévision bornée de position
et de mouvement. PURSUE utilise la vitesse
observée. INTERCEPT propose une rencontre dans une
enveloppe de vitesse avec cible linéaire.
Le nouveau mode doit intégrer une accélération
fournie explicitement par l'hôte et garder
l'admission physique commune.

### P01 — Distinguer extrapolation et estimation

Comparer la prévision linéaire, le modèle à
accélération constante sur une fenêtre déclarée
et un filtre dynamique qui estime l'accélération.
Une mesure peut être renouvelée par l'hôte sans
état caché dans le registre. Évaluer la durée
d'avance explicite, la validité de l'observation,
la limite de l'accélération et la position
résolue sans ajouter d'autorité.

Reynolds recalcule la poursuite à partir de la
cible prévue. Kalman distingue l'état observé
de sa propagation dans un modèle dynamique.
Singer étudie la durée et la corrélation des
manœuvres de cibles. Ces résultats motivent une
fenêtre bornée et une accélération déclarée par
l'hôte. Leurs garanties n'étendent pas le contrat
de prévision aux manœuvres imprévues.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Kalman, Linear Filtering and Prediction](https://people.duke.edu/~hpgavin/SystemID/References/Kalman-JBE-1960.pdf) ·
[Singer, Maneuvering Target Tracking](https://doi.org/10.1109/TAES.1970.310128)

### Critères de fin

1. Définir les données, unités, horizons,
   limites et erreurs de la prévision.
2. Qualifier accélération nulle, transversale
   et opposée, avec limites numériques.
3. Qualifier une trajectoire admise sur support
   et en volume vers la cible prévue.
4. Vérifier expiration, refus physique et repli,
   puis actualiser le catalogue. Le rendez-vous
   reste une tâche distincte.

### Prochaine action

Auditer les données des cibles et le réglage
de prédiction du profil. Comparer une extension
de l'observation au point prédit explicite.
