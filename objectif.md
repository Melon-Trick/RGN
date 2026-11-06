# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25a — Suivre le prédécesseur d'une file locale

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent une file
qui avance sous les mêmes limites physiques que les
autres mouvements. QUEUE suit un ordre local connu.
Le noyau dispose du voisinage daté, des affectations
révisées, du suivi de cibles mobiles et des reçus
de mouvement. Le banc Paper attend toujours
l'acceptation de l'EULA.

### P01 — Auditer l'ordre et l'écart de suivi

Comparer le prédécesseur donné par l'ordre de la
file, le voisin géométriquement le plus proche et
un guidage par créneaux. Définir la source du sens
de circulation, le traitement de la tête et
l'écart mesuré entre gabarits. Examiner l'arrêt
du prédécesseur, le changement de rang, le voisin
hors file et les observations périmées. L'ordre
de la file ne change aucune autorité active.

Reynolds déplace une cible derrière le leader et
amortit l'approche. Treiber et al. séparent la
vitesse libre de l'interaction longitudinale avec
le prédécesseur. Seyfried et al. mesurent la
relation entre espace et vitesse en file piétonne.
Ces mécanismes motivent l'audit de la préférence.
Le freinage et l'évitement physique gardent leurs
preuves propres.
[Reynolds, Leader Following](https://www.red3d.com/cwr/steer/LeaderFollow.html) ·
[Treiber et al., états de circulation](https://arxiv.org/abs/cond-mat/0002177) ·
[Seyfried et al., déplacement en file](https://arxiv.org/abs/physics/0506170)

### Critères de fin

1. Définir ordre, sens, distance et révisions avec
   quotas publics et limites explicites.
2. Qualifier tête, arrêt, reprise, changement de
   prédécesseur et refus sans observation cohérente.
3. Observer les déplacements en Ground et Volume
   via l'évitement et les reçus existants.
4. Documenter les mesures et actualiser le catalogue.

### Prochaine action

Auditer les observations et la composition de
MAINTAIN_RANGE avec les limites de freinage.
