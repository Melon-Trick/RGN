# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T16h : enchaînement du steering orienté

### Contexte et exigences

U06 demande des axes combinables et réutilisables. [D66 et D67](docs/kernel.md#steering-multi-axis)
qualifient distance, tangente et cap, puis la réalisation physique
sur une phase locale. Le suivi d'un guide admet déjà une nouvelle
phase depuis l'observation réelle sous la même autorité, mais ses
jonctions verrouillent l'identité d'état hôte. Une suite orientée
doit conserver cette protection aux événements obligatoires tout
en autorisant les changements de pose que le modèle peut réaliser.

Le premier scénario est un déplacement circulaire autour d'une
cible, avec distance et visée régulées pendant plusieurs phases.
Il réutilise les stratégies existantes. L'état durable est isolé
par corps, avec des crédits et une mémoire bornés. Une composition
refusée ne change ni le plan ni l'autorité physique.

### Travail et critères de fin

1. Auditer les jonctions et permissions dans `MovementPhasePolicy`,
   la préparation commune et `PathFollowingBuilder`. Comparer une
   extension bornée d'admission, un raccord aux extrémités déclarées
   par l'hôte et l'enchaînement de commandes locales. Mesurer l'effet
   sur les états de recherche et les durées de vie. S'appuyer sur
   Reynolds (séparation steering/locomotion), Shoemake (continuité
   des rotations) et LaValle (couverture continue de chaque phase)
   dans le [catalogue de sources](docs/research/refoundation_sources.md).
   Vérifier les sources primaires pour le suivi circulaire discret
   et la stabilité avant de fixer la loi de composition.
2. Définir les jonctions où l'orientation peut changer, la continuité
   des vitesses, la fraîcheur des observations et la sortie en cas
   d'impossibilité. Les contacts et événements verrouillés conservent
   leur sens. Réutiliser la validation orientée avant chaque
   commande et la même autorité jusqu'à l'arrêt observé.
3. Qualifier trois à cinq catégories ciblées, dont la continuité
   de l'autorité sur plusieurs phases, la distance et la visée
   réellement observées au sol et en volume, les refus de collision
   ou de jonction, les observations périmées et les quotas.
   Consigner l'erreur mesurée et les hypothèses. Mettre le
   [catalogue](docs/steering_coverage.csv) à jour pour la seule
   recette démontrée, et livrer par lots.

### Prochaine action

Relever les champs verrouillés par `preparePhase`, les références
de modèle conservées par les commandes et les conditions d'admission
du guide. Construire un cas circulaire où la deuxième phase démarre
avec une pose non nulle observée et où une troisième phase est
refusée si son balayage touche un obstacle. Définir le raccord et ses
sources avant d'écrire le contrat.
