# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24w — Enchaîner des points de patrouille observés

### Contexte et exigences

U03, U04, U06 et U19 demandent des intentions composables et
des déplacements réalisables par l'hôte. PATROL parcourt une
liste ordonnée et PING_PONG inverse l'ordre aux extrémités.
Les primitives d'approche, le suivi et l'autorité disposent
déjà de leurs propres reçus. Il reste à définir quand le
séquenceur peut sélectionner le point suivant. Le
[banc Paper](docs/build.md#minecraft-ground-pending) attend
l'acceptation de l'EULA.

### P01 — Auditer le curseur et la confirmation d'arrivée

Comparer un curseur borné par agent, un itinéraire déroulé
en mémoire et un choix du point le plus proche à chaque pas.
Distinguer l'index du point courant de la progression d'une
phase physique. Examiner les listes vides, le point unique,
les doublons, le sens aux extrémités, les révisions et les
reçus retardés. Un point inaccessible doit garder un état
explicite. Un changement de cible ne donne aucune autorité
de mouvement par lui-même.

Nav2 séquence des points via son action de navigation et
distingue les échecs. ArduPilot expose la répétition d'une
mission et une condition d'arrivée. Godot distingue la
boucle ordonnée du retour en sens inverse aux extrémités.
Ces mécanismes motivent un curseur distinct des commandes
physiques. L'animation ne qualifie aucun déplacement physique.
[Nav2, Waypoint Follower](https://github.com/ros-navigation/navigation2/blob/main/nav2_waypoint_follower/README.md) ·
[ArduPilot, Mission Commands](https://ardupilot.org/plane/docs/common-mavlink-mission-command-messages-mav_cmd.html) ·
[Godot, LoopMode](https://docs.godotengine.org/en/stable/classes/class_animation.html)

### Critères de fin

1. Définir une liste révisée et une progression bornée
   pour la boucle et l'aller-retour.
2. Qualifier les limites de liste, les changements de sens
   et la progression seulement après confirmation d'arrivée.
3. Observer l'enchaînement sur support et en volume sous
   les propriétaires existants, avec un refus sans saut implicite.
4. Documenter les garanties et limites, actualiser le
   catalogue et rejouer les régressions ciblées.

### Prochaine action

Examiner les reçus d'arrivée et les données de parcours.
Déterminer le contrat minimal d'un curseur qui compose ces
services.
