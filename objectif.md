# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25g — Suivre les surfaces et le relief

### Contexte et exigences

U03, U04, U06, U19, U20 et U21 demandent des
préférences compatibles avec les contacts et les
mouvements décrits par l'hôte. FOLLOW_SURFACE
régule une distance signée à une surface.
TERRAIN_FOLLOW conserve une garde relative au
relief selon un axe déclaré. CLIMB_DIRECTION guide
la progression sur un support déclaré grimpable.
Le noyau dispose de champs tangents, de régulation
sur plan, de contacts et de mouvements déclarés.

### P01 — Séparer géométrie, préférence et preuve de contact

Comparer le plan tangent local, la mesure du terrain
dans un axe déclaré et une requête hôte d'anticipation.
Identifier les observations à dater, les transitions de
support et le traitement des surfaces ambiguës ou
absentes. Distinguer la direction de progression des
capacités de contact et de freinage réellement
validées par le modèle de mouvement.

Detour borne les requêtes locales sur le navmesh.
Miki et ses coauteurs distinguent l'observation à
distance de la perception au contact. Bretl montre
pourquoi le mouvement sur une paroi dépend des
contacts et de l'équilibre. Ces références motivent
des contrats distincts pour la géométrie et le
mouvement. Le noyau garde les modèles hôtes et
les contrôles de trajectoire.
[Recast Navigation, dtNavMeshQuery](https://recastnav.com/classdtNavMeshQuery.html) ·
[Miki et al., Perceptive Locomotion](https://doi.org/10.1126/scirobotics.abk2822) ·
[Bretl, Free-Climbing Robot](https://ai.stanford.edu/~latombe/papers/ijrr-bretl-06/paper.pdf)

### Critères de fin

1. Définir les données de surface, de garde, de
   projection et de contact sous révision et quota.
2. Qualifier le maintien de la distance et de la
   garde sur des géométries non horizontales.
3. Qualifier une direction de progression sur un
   support grimpable fourni par l'hôte et le refus
   sans capacité, sans support ou sans observation.
4. Vérifier le passage entre observations et le repli
   sous la même autorité, puis actualiser le catalogue.

### Prochaine action

Auditer SURFACE_FLOW, la correction de plan et les
modèles de contact pour retenir une composition qui
sépare la consigne de la preuve physique.
