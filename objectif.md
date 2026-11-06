# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24d — Cible de steering liée à un repère mobile

### Contexte et exigences

U04–U06 et U19 demandent des modes composables, avec les données
et capacités fournies par l'hôte. `MOVE_TO_OFFSET` du
[catalogue](docs/steering_coverage.csv) demande de rejoindre un
point exprimé relativement à une pose. `MAINTAIN_RELATIVE_POSE`
exige aussi un cap relatif. Le registre reçoit actuellement
des points du monde et éventuellement une vitesse linéaire.
Le suivi et l'exécution restent ceux des tranches précédentes.
Le [banc Paper](docs/build.md#minecraft-ground-pending) attend
toujours l'acceptation de l'EULA.

### P01 — Identifier le contrat de transformation utile aux recettes

Étudier le raccord d'une pose et d'un offset locaux aux cibles
existantes. Le résultat doit rester en coordonnées du monde
et dans l'epoch de l'observation hôte. Le point déplacé porte
la vitesse de l'origine et la composante due à la rotation.
Distinguer une position évaluée à l'instant du snapshot d'une
prévision. La seconde exige un modèle et un horizon explicites.
Qualifier d'abord la translation vers le point relatif. Le
contrôle d'une orientation relative aura ses propres critères.

Une translation seule perdrait l'offset dès que la cible tourne.
Inférer un repère depuis la vitesse échouerait au repos et
lors d'un déplacement latéral. Dupliquer le calcul dans chaque
mode disperserait les contrôles de repère et de validité.
Documenter les conventions du repère, les hypothèses de
prédiction et le coût avant de fixer le raccord.
[Reynolds, steering et offset pursuit](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) ·
[Lynch et Park, transformations rigides](https://modernrobotics.northwestern.edu/nu-gm-book-resource/3-3-1-homogeneous-transformation-matrices/) ·
[ROS REP 105, conventions de repères](https://www.ros.org/reps/rep-0105.html)

### Critères de fin

1. Exprimer l'offset dans une pose hôte cohérente avec son
   repère, son instant et ses vitesses observées.
2. Qualifier le calcul sur cible fixe, en translation et
   en rotation, avec refus des entrées incohérentes.
3. Réutiliser une stratégie existante pour réaliser la
   translation vers le point relatif sous le contrôle
   physique en Ground et Volume.
4. Vérifier les budgets et les régressions des cibles
   cinématiques et du suivi touché.
5. Documenter le périmètre testé. Actualiser le catalogue
   pour les recettes effectivement qualifiées.

### Prochaine action

Auditer les représentations de pose et de cible existantes.
Choisir un raccord de transformation et d'epoch sans copie
de monde ni historique caché dans le registre.
