# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24l — Réguler une distance signée à un plan hôte

### Contexte et exigences

U02, U04, U06 et U19 demandent des modes de steering composables,
paramétrés et réalisables avec les mouvements déclarés. Le
[classement des intentions](docs/navigation.md) regroupe
`MAINTAIN_PLANE`, `MAINTAIN_ALTITUDE` et `MAINTAIN_DEPTH` autour
d'un repère hôte. La [fenêtre Studio](docs/studio.md#local-steering-desktop)
expose déjà la translation physique et les reçus du steering local.
Le [banc Paper](docs/build.md#minecraft-ground-pending) attend
l'acceptation de l'EULA.

### P01 — Étudier une primitive de régulation normale

Évaluer une préférence de correction le long d'une normale
déclarée, depuis la distance signée et la vitesse observée.
Le plan et le sens de la normale viennent de l'hôte. Une
altitude et une profondeur peuvent partager le calcul sous
des repères distincts. Auditer le raccord avec la translation
tangentielle, les limites du profil, les epochs et la préparation
physique du builder avant de figer le contrat.

Une coordonnée Y globale rendrait la convention implicite.
Une variante de SEEK vers un point fixe attirerait aussi
le corps le long du plan. Une contrainte dure de position
serait un autre contrat, à prouver sur la trajectoire entière.
Comparer la projection d'une préférence existante et un
terme normal autonome selon la conservation de la tangente,
la saturation commune et les limites de l'hôte.
[Reynolds, steering et locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[PX4, boucles position et vitesse bornée](https://docs.px4.io/main/en/flight_stack/controller_diagrams#multicopter-position-controller) ·
[LaValle, planification sous contraintes différentielles](https://lavalle.pl/planning/ch14.pdf)

### Critères de fin

1. Définir les entrées typées, unités et limites, avec une
   convention de repère explicite et le registre existant.
2. Qualifier la correction des deux côtés du plan, la consigne
   atteinte et la composition avec un déplacement tangent.
3. Réaliser un mouvement observé avec le builder physique et
   vérifier le refus d'une correction hors capacité.
4. Vérifier les entrées et budgets invalides ainsi que les
   régressions directes. Documenter les limites de la primitive.

### Prochaine action

Auditer `SteeringComposition`, ses axes et l'évaluation des
profils. Comparer les formes du terme normal avec les
préférences linéaires et la résolution hôte existantes.
