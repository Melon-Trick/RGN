# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T104 — Qualifier les formes de blocs non cubiques en Volume Paper

### Contexte et exigences

U03, U07 et U19–U22 demandent de valider le mouvement et le
corps sur la géométrie fournie par l'hôte, sous quotas. Le
[détour T103](docs/build.md#minecraft-connected-flight-route)
utilise une capture de blocs pleins. Paper expose aussi des
formes composées de plusieurs boîtes. Un plafond partiel doit
laisser passer le corps lorsqu'il reste réellement dégagé.

### P01 — Capturer les composantes de collision sous quota

Étudier le contrat de `VoxelShape` dans le build Paper épinglé
et vérifier son repère avec une forme translatée. Conserver
le traitement compact des cellules pleines ou vides et
stocker les composantes seulement pour les cellules partielles.
Distinguer les plafonds de cellules et de boîtes, les régions
inconnues et les géométries dont le contrat reste à qualifier.
Valider les balayages par intersection des boîtes fermées et
reprendre la vérification de fraîcheur de la capture.

Une seule boîte englobante perd les dégagements entre les
composantes. Une décomposition uniforme densifie les cellules
pleines et augmente le travail. Le premier corpus couvre les
formes contenues dans leur bloc, dont dalles et escaliers.
Une forme débordante ou dépendante d'un contexte inconnu doit
recevoir un statut explicite. Les règles de support Ground
gardent leur validation physique dédiée.
[Paper, VoxelShape et boîtes de collision](https://jd.papermc.io/paper/26.1.2/org/bukkit/util/VoxelShape.html) ·
[Ericson, intersection et balayage d'AABB](https://realtimecollisiondetection.net/books/rtcd/toc/index.html) ·
[Box2D, séparation des requêtes de candidats et de collision](https://box2d.org/documentation/md_collision.html)

### Critères de fin

1. Vérifier le repère des boîtes d'une forme Paper réelle et
   conserver les composantes sous leurs quotas.
2. Admettre le passage dans le dégagement d'une forme partielle
   et refuser un trajet qui touche la même forme.
3. Distinguer changement de forme, couverture manquante,
   forme hors contrat et ressources épuisées.
4. Rejouer les contrats Volume et les scénarios connectés
   directement concernés, sur les hôtes déjà disponibles.

### Prochaine action

Lire `BlockSnapshot`, `VolumeTerrain` et les bancs Paper.
Vérifier les composantes renvoyées pour une dalle et un
escalier, puis définir leur représentation bornée dans la
capture existante.
