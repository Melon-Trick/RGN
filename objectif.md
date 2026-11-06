# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T27e — Réception à une hauteur différente sur Paper

### Contexte et exigences

U03 et U19–U23 demandent de composer les mouvements décrits par
l'hôte avec la géométrie et le corps, puis d'observer leurs effets
sous l'autorité existante. Le [franchissement Paper T27d](docs/build.md#minecraft-player-native-gap)
a qualifié deux appuis distincts de même hauteur. Il a aussi
qualifié le refus d'un obstacle et d'une réception hors de portée.
Le modèle coplanaire et son enveloppe agrégée ne distinguent pas
encore un bord montant, une réception plus basse et un choc de
côté. Qualifier ces situations sur des blocs pleins avant d'étendre
les matières et les formes.

### P01 — Vérifier les contacts et les collisions à l'échelle du tick

Prendre l'ordre de déplacement et de résolution du client 26.1.2
comme contrat hôte à vérifier dans le binaire épinglé. Capturer
les formes de collision dans une zone bornée sur plusieurs niveaux.
Déterminer l'appui et la hauteur à partir de la position et du
gabarit réellement obtenus après la résolution. La preuve doit
couvrir le déplacement à l'intérieur du tick, y compris contre
la face d'une plateforme. Garder la trace échantillonnée, le
quota et l'autorité native existants.

Une interpolation entre hauteurs inventerait un contact. Un test
des deux extrémités pourrait manquer un choc de côté. Une seule
boîte couvrant tout le saut peut inclure une face que le corps
évite effectivement. Évaluer d'abord des enveloppes locales
calées sur les sous-déplacements du client. Refuser explicitement
les états et les résolutions qui sortent du modèle vérifié.
[Paper, formes de collision](https://jd.papermc.io/paper/26.1.2/org/bukkit/block/Block.html#getCollisionShape()) ·
[Mojang, version cliente épinglée](https://www.minecraft.net/en-us/article/minecraft-java-edition-26-1-2) ·
[LaValle, propagation sous contraintes](https://lavalle.pl/planning/ch14.pdf) ·
[Box2D, collisions entre pas de simulation](https://box2d.org/documentation/md_simulation.html)

### Critères de fin

1. Reproduire hors serveur la résolution vérifiée sur les
   plateformes plus haute et plus basse, avec un gabarit réel.
2. Vérifier le balayage complet et le refus d'une face rencontrée
   pendant le saut. Rejouer le contrat coplanaire.
3. Observer sur le joueur Paper le départ, le regard, la réception
   à l'autre hauteur et le repos confirmé par le noyau.
4. Vérifier un refus avant ordre en cas de portée insuffisante ou
   de collision. Distinguer données absentes et contact impossible.

### Prochaine action

Inspecter le déplacement de l'entité et l'ordre des axes dans le
client épinglé. Établir les tests de résolution avec des formes
pleines sur deux niveaux, puis raccorder le résultat à la capture
Paper et au validateur de trace existant.
