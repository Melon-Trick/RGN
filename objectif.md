# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T148 — Qualification commune des dimensions et des repères

### Contexte et exigences

U21 demande des contrats communs pour le plan 2D, les surfaces à
relief 2,5D et l'espace libre 3D. Les [preuves dimensionnelles du backlog](remaining.md)
couvrent déjà le plan, les rampes, les niveaux superposés et les
[jonctions Ground–Volume](docs/kernel.md#ground-volume-transitions).
Les tests sont répartis entre le noyau, le transport et Studio.
Il faut relier les capacités annoncées aux preuves, puis exercer
les écarts sur le parcours de production correspondant.

### Décisions à éprouver

Recenser les contrats par capacité et repère, avec la géométrie,
le corps, les mouvements et les reçus effectivement testés.
Comparer le même scénario de chaque capacité dans son repère
de référence puis dans un repère compatible transformé. Vérifier
l'équivalence des états et des observations dans les unités
hôtes, avec les tolérances déjà déclarées. Une différence de
capacité, par exemple entre un corps contraint au plan et un
corps libre, doit rester visible dans le résultat.

Un comptage de tests par module ne permet pas de savoir si une
jonction ou une orientation est couverte. Une matrice exhaustive
de toutes les combinaisons multiplierait les replays sans
distinguer les contrats. Retenir les paires de scénarios qui
isolent un invariant ou un refus, avec les hôtes réellement
qualifiés. Les orientations et transitions hors de leur périmètre
gardent un statut ouvert.

[LaValle, espace des configurations et contraintes du corps](https://lavalle.pl/planning/ch4.pdf) ·
[ROS REP 103, unités et repères](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst) ·
[Detour, liaisons à extrémités explicites](https://recastnav.com/structdtOffMeshConnection.html).

### Validation et prochaine action

Lire les contrats et fixtures 2D, Ground et Volume existants
et relever les écarts dans le backlog courant. Rejouer les
contrats directs Windows et Linux. Ajouter le premier scénario
manquant qui discrimine une contrainte de plan, un support à
relief ou une jonction orientée, avec comparaison de l'arrivée
observée et d'un refus physique. Utiliser les mêmes services
de préparation et d'exécution dans les deux repères comparés.

### Premier écart à fermer

Les essais existants ont une paire 2D en C et Java, des paliers
superposés réorientés dans le noyau et des jonctions Ground–Volume
en trois repères. Le banc de rampe n'exerce le relief qu'avec la
verticale +Y. Rejouer la rampe et la marche natives à verticale
−Z avec translation, sans changer le solveur. Comparer les
observations locales et les reçus de fin. Dans le banc de rampe
C et Java, vérifier également la tangence de la vitesse et la
fermeture physique d'un passage qui coupe le support sur toute
sa largeur. Les coordonnées changent dans l'hôte du banc. Le
provider, les profils et le protocole de reçus restent partagés.
