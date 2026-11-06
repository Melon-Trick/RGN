# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24t — Borner un déplacement autour d'une ancre

### Contexte et exigences

U03, U04, U06 et U19 demandent des mouvements composables et
réalisables par l'hôte. HOLD_RADIUS cherche à revenir dans un
rayon. LEASH exige de limiter les déplacements autorisés autour
d'une ancre. Le [maintien 3D](docs/studio.md#hover-under-gravity)
dispose déjà d'une bande de préférence. Il reste à distinguer
cette régulation d'une limite vérifiée pendant le mouvement et
le repli. Le [banc Paper](docs/build.md#minecraft-ground-pending)
attend l'acceptation de l'EULA.

### P01 — Auditer la référence, la preuve et le repli

Comparer une bande radiale souple, une contrainte sur l'état
terminal et une preuve continue par les bornes de trajectoire.
Préciser la référence du corps à limiter, le repère, la durée,
le périmètre de la preuve et le sort d'un départ hors rayon.
Vérifier les propriétaires capables de garder la contrainte
entre préparation, commandes et repli. Un déplacement peut
sortir puis rentrer entre deux extrémités valides. Une projection
de vitesse locale peut aider à choisir une phase, mais sa borne
instantanée ne suffit pas à certifier toute la trajectoire.

LaValle décrit la validation de segments entiers à partir de
bornes. MoveIt distingue les contraintes d'un chemin des
conditions d'arrivée. Ames et al. formalisent la tenue d'un
ensemble sous dynamique admissible. Ces travaux motivent une
preuve portée par le mouvement exécuté et des refus explicites
en cas de couverture insuffisante. Leurs méthodes de planification
ou de contrôle ne démontrent pas la faisabilité des mouvements RGN.
[LaValle, Checking a Path Segment](https://lavalle.pl/planning/node217.html) ·
[MoveIt, MotionPlanRequest](https://github.com/moveit/moveit_msgs/blob/ros2/msg/MotionPlanRequest.msg) ·
[Ames et al., Control Barrier Functions](https://arxiv.org/abs/1609.06408)

### Critères de fin

1. Qualifier HOLD_RADIUS comme préférence et définir la
   garantie distincte de LEASH pour un mouvement local.
2. Contrôler la limite dans le repère courant avec le modèle
   et les quotas existants, y compris un dépassement entre
   deux extrémités admissibles.
3. Vérifier le raccord à l'autorité, l'interruption et les
   refus de preuve sans effet, sur support et en volume.
4. Documenter les garanties et limites, actualiser le catalogue
   et rejouer les régressions des consommateurs directs.

### Prochaine action

Auditer la préparation et les preuves de balayage et de repli.
Déterminer où la contrainte doit être conservée pour rester
applicable jusqu'au reçu physique.
