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

### P02 — Associer une cible à une exécution existante

Le curseur emprunte une liste immuable que plusieurs agents
peuvent partager. Il garde seulement l'index, le sens et le
permis du tronçon attendu. Le déroulage multiplierait la
mémoire et le choix par proximité permettrait de sauter un
point après un refus. Le modèle retenu transpose l'ordre de
Nav2, la condition d'arrivée d'ArduPilot et les deux sens
de Godot sans leur déléguer la physique.

L'hôte associe une exécution encore prête. Le curseur avance
après son arrivée observée, autorité libérée, corps et monde
conformes, et dans les tolérances publiques de position et
de vitesse. Une arrivée inconnue attend. Un tronçon terminé
en échec ou hors tolérance rend le même point disponible
pour une nouvelle tentative explicite. Une liste révisée
impose un nouveau curseur après règlement de l'ancienne
exécution. Un point unique se stabilise, et deux positions
identiques restent deux indices.

La mémoire et le travail du curseur restent O(1) par appel,
hors liste partagée, recherche et exécution. Les essais
couvrent les ordres, les révisions et reçus, puis les trajets
natifs Ground et Volume.

### Critères de fin

1. Définir une liste révisée et une progression bornée
   pour la boucle et l'aller-retour.
2. Qualifier les limites de liste, les changements de sens
   et la progression seulement après confirmation d'arrivée.
3. Observer l'enchaînement sur support et en volume sous
   les propriétaires existants, avec un refus sans saut implicite.
4. Documenter les garanties et limites, actualiser le
   catalogue et rejouer les régressions ciblées.

### Validation

Les quatre catégories et les sept régressions passent
sur Windows et Linux, avec les quatre catégories sous
ASan/UBSan. Le format, le nommage et le catalogue sont
vérifiés. Le [résultat](docs/kernel.md#waypoint-cursor)
décrit le raccord par Plan et les limites d'intégration.

### Prochaine action

Commiter la qualification et passer à l'exploration bornée.
