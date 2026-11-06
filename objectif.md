# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24m — Donner une consigne de déplacement dirigé

### Contexte et exigences

U02, U04, U06 et U19 prévoient des intentions de steering
composables et des mouvements fournis par l'hôte. Les entrées
`MOVE_DIRECTION` et `MOVE_VELOCITY` décrivent une consigne
directe. Le [contrôle normal](docs/kernel.md#steering-plane)
peut déjà compléter une préférence de translation. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend
l'acceptation de l'EULA.

### P01 — Étudier des consignes typées dans le registre actuel

Comparer une direction accompagnée d'une vitesse et un vecteur
de vitesse en unités hôte. Fixer la représentation du repère,
la portée temporelle et le sens d'une consigne nulle. Auditer la
réutilisation de l'axe linéaire et des limites de profil, ainsi
que la composition avec la régulation normale, l'orientation
et l'évitement.

Une cible spatiale fictive introduirait un point et une distance
dépourvus de sens pour la consigne. Réutiliser MATCH_VELOCITY en
fabriquant une observation ferait passer une préférence pour
la mesure d'un tiers. Une application directe de la vitesse
contournerait le mouvement déclaré et le contrôle du corps.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, consignes de vitesse et repères](https://docs.px4.io/main/en/flight_modes/offboard) ·
[RVO2, préférence de vitesse et résolution](https://gamma-web.iacs.umd.edu/RVO2/documentation/2.0/using.html)

### Critères de fin

1. Rendre la consigne typée, configurable et substituable via
   le registre existant.
2. Qualifier les conventions de direction, vitesse et repère,
   les limites et la composition avec les autres axes.
3. Observer la réalisation et le refus de capacités incompatibles
   au moyen du builder physique, avec les régressions directes.
4. Documenter le contrat, les résultats et les limites.

### Prochaine action

Auditer les entrées de l'axe linéaire et les stratégies existantes.
Vérifier la représentation des consignes sans observation externe
et la manière de les composer avec un plan hôte.
