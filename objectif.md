# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25n — Interception à horizon borné

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent INTERCEPT.
La poursuite actuelle prédit une position en fonction
d'une estimation de temps. L'interception demande
un point et un temps compatibles avec un modèle
d'atteignabilité explicite. Le builder et l'hôte
gardent la validation de la trajectoire du corps.

### P01 — Séparer rencontre cinématique et admission physique

Comparer l'avance heuristique, le premier instant
où une enveloppe de vitesse atteint la cible à
vitesse constante et une recherche qui intègre
les contraintes de locomotion. Une racine dans
le modèle isotrope fournit une candidature.
Les vitesses initiales, les accélérations, les
contacts et le monde peuvent changer sa faisabilité.
Définir la manière de vérifier l'horizon et
de rapporter un refus ou une absence de solution.

Reynolds réévalue la prédiction d'une cible mobile
dans la boucle de steering. Buzikov et Galyaev
traitent l'interception sous une contrainte de
courbure. Tresilian distingue temps estimé et
réalisabilité de l'action interceptive sous son
modèle. Ces travaux motivent la séparation des
hypothèses de prévision et des contrôles hôtes.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Buzikov et Galyaev, Time-Optimal Interception](https://doi.org/10.1134/S0005117921050015) ·
[Tresilian, Timing Control](https://era.ed.ac.uk/server/api/core/bitstreams/c07d4c5c-edf1-43d7-81b8-e08606eb4c32/content)

### Critères de fin

1. Définir les observations, l'horizon, le modèle
   d'atteignabilité et les refus explicites.
2. Qualifier les cas statique, transversal, fuyant
   et dégénéré avec le même calcul.
3. Qualifier un point d'interception sur support
   et en volume avec admission hôte.
4. Vérifier l'absence de solution, l'expiration et
   le repli, puis actualiser le catalogue. La
   prédiction accélérée et le rendez-vous restent
   des tâches distinctes.

### Prochaine action

Auditer PURSUE, les limites de prédiction et la
préparation d'une trajectoire hôte. Évaluer les
cas de racines proches de zéro et le coût de la
qualification physique.
