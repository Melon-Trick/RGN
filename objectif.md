# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25f — Suivre des champs partagés

### Contexte et exigences

U02, U03, U04, U06, U07, U08 et U19 demandent
un guidage réutilisable pour plusieurs agents, sous
quota et indépendant de leur locomotion. FLOW_FIELD
suit un champ commun vers une destination.
VECTOR_FIELD suit un champ défini par l'hôte.
SURFACE_FLOW suit la composante tangentielle sur
un support observé. Les commandes restent soumises
à l'admission physique et aux reçus existants.

### P01 — Séparer calcul du champ, échantillonnage et mouvement

Comparer la recherche individuelle, un champ vers
une destination construit une fois sur une source
physique révisée, et une source analytique hôte.
Auditer la réutilisation du graphe et des coûts de
recherche pour un champ partagé. Distinguer la
mémoire commune de celle de chaque agent, les
données manquantes et la valeur nulle explicite.
Définir le repère, l'instant, la révision et la
relation avec l'observation de support.

Reynolds présente le suivi d'un champ comme une
préférence locale. Continuum Crowds calcule un
potentiel partagé à partir d'un modèle continu.
Emerson sépare l'intégration des coûts et la
consommation de champs par tuiles. Ces approches
motivent la comparaison et leurs hypothèses de
densité, de grille et de locomotion doivent rester
distinctes du contrat physique du noyau.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Treuille et al., Continuum Crowds](https://grail.cs.washington.edu/projects/crowd-flows/78-treuille.pdf) ·
[Emerson, Crowd Pathfinding and Steering Using Flow Field Tiles](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter23_Crowd_Pathfinding_and_Steering_Using_Flow_Field_Tiles.pdf)

### Critères de fin

1. Définir et qualifier le champ partagé vers une
   destination et le champ hôte avec un contrat
   commun de consommation datée et des quotas.
2. Qualifier le suivi en volume et la projection
   tangentielle sur un support, avec conservation
   des contraintes de mouvement.
3. Vérifier le partage entre agents compatibles,
   les valeurs nulles et les refus de couverture
   ou de révision incohérente.
4. Documenter les mesures et actualiser le catalogue.

### Prochaine action

Auditer les sources de graphe, le noyau Dijkstra
et les préférences de direction et de vitesse pour
choisir la représentation du champ et son raccord.
