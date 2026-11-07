# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T97 — Qualifier le parcours Volume sur Paper

### Contexte et exigences

U03 et U19–U22 demandent de composer des mouvements déclarés par l'hôte
dans le même noyau. Les [bindings Volume](docs/build.md#java-volume-execution)
qualifient la recherche et les reçus sur l'hôte de test Java. Le
[banc Paper](docs/build.md#minecraft-coordinated-ground) qualifie les
hitboxes et les reçus sur support. Raccorder le même contrat
d'exécution à un corps libre réellement observé sur le serveur.

### P01 — Partager la capture et le contrat d'exécution

Le banc transmet la géométrie de collision Paper dans un repère Volume
local. Une capture bornée fournit au provider sparse la classification
et au validateur hôte les balayages conservatifs du corps. Les zones
hors capture sont inconnues. Utiliser la recherche et les quotas
existants et observer les effets des vitesses avec l'horloge de Paper.
Partager le cycle de commande et de reçu du pilote avec Ground et
isoler les conditions d'appui, la gravité et les axes contrôlés.

Un chemin calculé sur des points ignorerait les plafonds et le gabarit.
Téléporter le corps vers les références effacerait les collisions
physiques et le temps de réaction. Calibrer un corps que l'hôte peut
piloter sur trois axes et dont les collisions restent actives. Vérifier
cette propriété avant de retenir le type d'entité. Désactiver la
gravité d'un ArmorStand dans le build épinglé active `noPhysics`
et bloque `travel`. Ce comportement est confirmé par le bytecode
local de `CraftArmorStand.setGravity` et `ArmorStand.travel`.
La qualification cible un serveur isolé et un corps sous contrôle de
l'hôte. Le vol du joueur connecté reste une tranche distincte.
[Paper, contrat d'entité](https://jd.papermc.io/paper/26.1.2/org/bukkit/entity/Entity.html) ·
[Retour Paper sur ArmorStand](https://github.com/PaperMC/Paper/issues/11388) ·
[Hornung et al.](https://www.arminhornung.de/Research/pub/hornung13auro.pdf) ·
[Hart, Nilsson et Raphael](https://ai.stanford.edu/~nilsson/OnlinePubs-Nils/PublishedPapers/astar.pdf)

### Critères de fin

1. Qualifier le déplacement sur trois axes et la collision réelle
   du corps retenu, avec lecture de sa hitbox et de sa vitesse.
2. Trouver et exécuter un détour 3D qui contourne un solide Paper,
   jusqu'à une arrivée observée sans changer de propriétaire.
3. Refuser un volume infranchissable, une couverture incomplète
   et un quota épuisé sans commande physique.
4. Interrompre le corps en espace libre puis confirmer son maintien
   observé et le règlement de l'autorité.
5. Rejouer les contrats et les régressions Paper directement touchés
   sous Windows et Linux x64, dans le même banc local borné.

### Prochaine action

Tracer les contrats de `VolumeHost`, la capture Paper existante et
la préparation physique du pilote. Vérifier le comportement réel
d'un corps libre avant de raccorder le détour au provider natif.
