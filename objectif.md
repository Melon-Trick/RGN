# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24v — Sortir d'une zone ou la contourner

### Contexte et exigences

U03, U04, U06 et U19 demandent des intentions composables avec les
contraintes du monde hôte. AVOID_POINT s'éloigne d'un point fixe.
AVOID_REGION vise la sortie ou le contournement d'une zone signalée.
Le [choix régional](docs/kernel.md#steering-region-target) sélectionne
déjà une cible hôte. Il reste à définir les états et les contraintes
du déplacement lorsqu'une zone devient indésirable, notamment si le
corps s'y trouve au moment de la décision. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend l'acceptation
de l'EULA.

### P01 — Auditer la répulsion, la sortie et le contournement

Comparer la répulsion de FLEE, une cible de sortie proposée par
l'hôte et le routage autour d'une exclusion du monde. Distinguer
une zone d'intention modifiable d'un obstacle physique et déterminer
qui fournit les points de sortie, la couverture et la permission
de repli. Qualifier l'absence de direction à la coïncidence, le
cas d'un corps déjà dehors et les sorties ou détours physiquement
impossibles. Une vitesse dirigée vers l'extérieur peut échouer
à franchir la frontière ou couper une autre composante de la zone.

Reynolds sépare la répulsion vers l'extérieur d'une réaction aux
obstacles. Nav2 distingue les zones utilisées pour planifier de
celles appliquées par le contrôle local. LaValle décrit la
validation d'un segment entier. Ces sources motivent une
composition explicite et une vérification de la trajectoire.
Leurs contrôleurs et représentations ne sont pas des dépendances.
[Reynolds, Flee et Obstacle Avoidance](https://www.red3d.com/cwr/steer/gdc99/) ·
[Nav2, Keepout Zones](https://docs.nav2.org/rolling/tutorials/general_tutorials/navigation2_with_keepout_filter/navigation2_with_keepout_filter/) ·
[LaValle, Checking a Path Segment](https://lavalle.pl/planning/node217.html)

### Critères de fin

1. Définir les entrées révisées, les comportements à la frontière
   et la distinction entre préférence et exclusion.
2. Qualifier l'éloignement, la sortie et le contournement avec
   les primitives et le monde existants.
3. Observer les effets et les refus sur support et en volume,
   avec les mêmes contrôles et reçus physiques.
4. Documenter les limites, actualiser le catalogue et rejouer
   les régressions ciblées.

### Prochaine action

Examiner FLEE, le résolveur régional et les exclusions du monde.
Identifier le raccord minimal pour conserver une sortie explicite
et contrôler le contournement.
