# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25q — Maintien d'un décalage sur cible mobile

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent
FOLLOW_OFFSET. T24d transforme un décalage
local en cible instantanée, avec la vitesse
tangentielle induite par la rotation. T25p
régule position et vitesse. Le maintien doit
être vérifié pendant plusieurs observations
sous une autorité continue.

### P01 — Composer les services existants

Réutiliser `resolveSteeringOffset` pour la cible
et une stratégie de convergence relative pour
le suivi. Comparer à un offset dans les axes du
monde, qui ne tourne pas avec la cible, et à un
contrôleur dédié, qui dupliquerait la régulation.
L'orientation du suiveur reste un axe indépendant.
Un point instantané doit être actualisé à chaque
frontière. Une prédiction de la rotation demanderait
un modèle hôte et une qualification séparée.

Reynolds décrit la construction d'un point
décalé dans la poursuite. Lynch et Park
distinguent la pose et la vitesse rigide selon
le repère. Desai, Ostrowski et Kumar décrivent
des positions relatives au leader sous
contraintes de locomotion. Ces modèles motivent
un point et une vitesse observés avec une
admission indépendante de la consigne.
[Reynolds, Steering Behaviors](https://www.red3d.com/cwr/steer/gdc99/) ·
[Lynch et Park, Modern Robotics](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-2-twists-part-1-of-2/) ·
[Desai, Ostrowski et Kumar, Formation Control](https://doi.org/10.1109/70.976023)

### Critères de fin

1. Identifier la composition publique minimale,
   ses unités et ses limites.
2. Qualifier le suivi d'un décalage configuré
   sur un repère en translation et rotation,
   en Ground et en Volume, sous la même autorité.
3. Vérifier les refus de repère, d'expiration ou
   de trajectoire et le repli déjà admis.
4. Actualiser le catalogue sans dupliquer les
   stratégies de cible et de correction.

### Prochaine action

Auditer MOVE_TO_OFFSET et les tests de pose
relative. Exercer le maintien continu avec la
cible d'offset et les contrôles existants.
