# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T98 — Qualifier les transitions Ground–Volume sur Paper

### Contexte et exigences

U03 et U19–U22 demandent des mouvements déclarés par l'hôte et un
même moteur pour les différents domaines. Le [binding mixte](docs/build.md#rotated-mixed-binding)
qualifie déjà les ports et une autorité commune en Java. Paper
dispose d'un [parcours sur support](docs/build.md#minecraft-ground-server)
et d'un [détour Volume observé](docs/build.md#minecraft-volume-server).
Relier ces preuves dans le même parcours d'un corps, sur le serveur.

### P01 — Relier les domaines par des ports physiques

Raccorder `MixedPlanner` aux captures et aux ports de commande
Paper existants. Déclarer le départ d'un support et la réception sur
un autre support en conservant la position et la vitesse observées
aux frontières. Valider l'enveloppe entière et l'appui demandé avant
de commander la transition. Garder l'autorité et les clés de reçu
du pilote commun. Un changement de mode physique est un effet de
l'hôte déclenché par une commande admissible.

Deux plans séparés avec un changement d'autorité laisseraient la
jonction physique sans preuve. Assimiler la réception à la proximité
géométrique ne prouverait pas le contact. Préserver les hypothèses
de T97 sur le mannequin et les blocs pleins. Mesurer la présence ou
l'absence d'appui à la fin des ticks qui traversent les ports et
garder le vol du joueur connecté dans sa propre qualification.
[LaValle, planification hybride](https://www.lavalle.pl/planning/) ·
[Detour, liens explicites hors maillage](https://github.com/recastnavigation/recastnavigation/blob/main/Detour/Include/DetourNavMesh.h) ·
[Paper, contrats physiques d'entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html)

### Critères de fin

1. Admettre un guide Ground–Volume–Ground et mesurer les deux ports
   sur le même mannequin, avec appuis, vitesses, clés et révisions.
2. Observer un départ réellement sans appui et une réception sur
   le support demandé, avec arrivée sous la même autorité.
3. Refuser un port obstrué et une réception sans support avant
   publication de l'effet concerné.
4. Rejouer les régressions Paper et Java directement touchées
   sous Windows et Linux x64.

### Prochaine action

Tracer les repères et les états d'entrée de `MixedPlanner`, puis
calibrer la réception sur le mannequin avant de relier les deux
ports au pilote de ticks existant.
