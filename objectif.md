# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24u — Choisir une cible dans une région

### Contexte et exigences

U03, U04, U06 et U19 demandent des intentions composables avec
les contraintes du monde hôte. SEEK_REGION vise un point
acceptable dans une région. Les stratégies d'approche prennent
déjà une cible ponctuelle. Il reste à distinguer l'appartenance
à la région, le choix d'une cible et la validation physique
de l'approche. Le [banc Paper](docs/build.md#minecraft-ground-pending)
attend l'acceptation de l'EULA.

### P01 — Auditer la sélection de cibles

Comparer un point fixé par l'hôte, la projection géométrique
sur une région et le choix parmi des cibles admissibles
fournies sous quota. Vérifier les repères et révisions, le
départ déjà dans la région, les régions disjointes, la stabilité
du choix et le refus quand aucune cible n'est disponible.
Un point géométriquement proche peut être séparé par un obstacle
ou incompatible avec le support. La cible reste une entrée de
l'approche et doit passer la préparation existante.

LaValle formule les buts comme un ensemble d'états. OMPL
sépare le prédicat d'appartenance de la génération de buts.
MoveIt associe les régions de but à des contraintes distinctes
de celles du chemin. Ces choix motivent des responsabilités
séparées, sans transposer un planificateur externe dans RGN.
[LaValle, formulation du problème](https://lavalle.pl/planning/node37.html) ·
[OMPL, Representing Goals](https://ompl.kavrakilab.org/core/goalRepresentation.html) ·
[MoveIt, MotionPlanRequest](https://github.com/moveit/moveit_msgs/blob/ros2/msg/MotionPlanRequest.msg)

### Critères de fin

1. Définir comment l'hôte exprime la région, l'appartenance
   et les cibles candidates sous le même repère.
2. Qualifier le choix borné et déterministe, le maintien sur
   place quand la position convient et les refus d'entrée.
3. Raccorder l'approche aux contrôles et reçus existants,
   sur support et en volume.
4. Documenter les garanties et limites, actualiser le
   catalogue et rejouer les régressions ciblées.

### Prochaine action

Auditer les contrats de cibles et de sources, puis identifier
le plus petit raccord qui permet de choisir une cible admissible.
