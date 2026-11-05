# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16j : orienter le corps selon son déplacement

### Contexte et exigences

U06 et le [catalogue utilisateur](docs/edgn/steering.txt) distinguent
FACE_VELOCITY, qui suit la vitesse actuelle, et LOOK_AHEAD, qui suit
une prédiction bornée du déplacement futur. FACE_TARGET et
[CIRCLE_STRAFE](docs/kernel.md#oriented-path-following) fournissent
déjà le calcul de cap, la composition et la validation orientée.
[Plan et Session](docs/kernel.md#owner-oriented-following) sélectionnent
la composition depuis le profil et utilisent le monde courant.

Les deux intentions réutilisent le contrat angulaire, les repères
et les limites du profil. Les hôtes restent propriétaires des
mouvements et de la validation physique. Une vitesse nulle ou
dégénérée ne donne aucune direction de visée par elle-même.

### Travail et critères de fin

1. Auditer le calcul du cap de FACE_TARGET, les observations
   cinématiques et les données de trajectoire disponibles dans
   la politique. Distinguer direction de vitesse observée,
   prédiction bornée de direction et point de suivi du guide.
   Comparer les alternatives en s'appuyant sur S01 (orientation
   et locomotion), S124 (rotation) et S130 (prédiction échantillonnée)
   dans le [catalogue de sources](docs/research/refoundation_sources.md).
   Vérifier les références primaires avant de fixer le contrat.
2. Réutiliser les primitives angulaires communes et les limites
   existantes. Définir le traitement de l'arrêt, de la marche
   arrière, d'une projection nulle et des observations périmées.
   Toute prédiction doit annoncer son horizon, son repère et
   son coût. La validation orientée vérifie le corps entier avant
   toute commande. Garder des fichiers séparés pour les stratégies
   qui apportent un calcul propre.
3. Qualifier trois à cinq catégories ciblées pour chaque tranche,
   dont le changement de cap en mouvement, l'arrêt et la reprise,
   un cas sur support et en volume, les refus d'observation et les
   quotas. Préserver FACE_TARGET et CIRCLE_STRAFE. Mettre à jour
   le catalogue pour les seules intentions démontrées.

### Prochaine action

Commencer par FACE_VELOCITY. Identifier la partie commune du calcul
angulaire et proposer une règle explicite pour la vitesse observée
nulle ou sans projection dans le plan. Monter un cas de changement
de direction sous un seul propriétaire avant d'étendre la même
composition à la prédiction de LOOK_AHEAD.
