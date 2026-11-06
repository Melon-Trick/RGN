# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25r — Suivi de la trace d'une cible

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent
TRAIL, le suivi derrière une cible selon son
mouvement récent. FOLLOW_OFFSET suit un axe
du repère, qui peut pointer ailleurs que le
mouvement. Un virage doit permettre de suivre
la trace récente dans l'ordre observé.

### P01 — Choisir la référence de suivi

Comparer un décalage derrière le cap, un point
sur l'historique récent fourni par l'hôte et un
suivi de route complet. Le décalage est simple
en ligne droite. Une fenêtre de positions
datées permet de retrouver le côté d'un virage
déjà franchi. La planification complète traite
les obstacles et transitions de locomotion,
avec des coûts et responsabilités distincts.
Évaluer une requête qui emprunte les observations
sous limites explicites de travail et de taille,
retourne une cible utilisable par le steering
existant et refuse un historique insuffisant.

Reynolds utilise un point derrière le leader.
Nestlinger, Rumetshofer et Solmaz qualifient
l'estimation d'une trace à partir d'une fenêtre
bornée sur des véhicules réels. Coulter montre
la sélection d'un point sur une trajectoire
échantillonnée et décrit les limites géométriques
du suivi. La sélection du point et l'admission du
corps restent des responsabilités distinctes.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Nestlinger et al., Leader-Based Trajectory Following](https://doi.org/10.3390/electronics11121866) ·
[Coulter, Pure Pursuit Path Tracking](https://publications.ri.cmu.edu/implementation-of-the-pure-pursuit-path-tracking-algorithm)

### Critères de fin

1. Définir l'ordre, les unités, les versions,
   la fraîcheur et les quotas des observations.
2. Vérifier ligne droite, virage, arrêt et trace
   insuffisante avec des résultats déterministes.
3. Exercer des phases Ground et Volume avec
   admission, refus et repli observés.
4. Actualiser le catalogue et documenter les limites
   de la trace par rapport au suivi d'une route.

### Prochaine action

Auditer les primitives de distance curviligne et
de cibles hôtes. Définir le contrat minimal et ses
cas de discontinuité avant d'ajouter un résolveur.
