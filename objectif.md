# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T24x — Générer des cibles bornées pour explorer

### Contexte et exigences

U03, U04, U06, U07 et U19 demandent des comportements
composables, sobres et configurables. WANDER demande une
dérive fluide, ROAM y ajoute une limite régionale et
RANDOM_POINT choisit une destination accessible. Le noyau
dispose déjà du suivi, de la sélection dans une région, du
contrôle de confinement et de l'autorité par reçus. Le banc
Paper attend toujours l'acceptation de l'EULA.

### P01 — Séparer la variation de cap, le choix du point et la preuve physique

Auditer un état aléatoire borné par agent, injecté ou initialisé
avec une graine explicite. Le comparer à un tirage partagé
et à un renouvellement indépendant du cap à chaque pas.
Distinguer une direction dont la variation est limitée
(WANDER), une exploration confinée (ROAM) et la sélection
d'une destination sur une liste ou une région hôte
(RANDOM_POINT). Un quota borné doit pouvoir s'épuiser sans
publier de destination. Déterminer comment conserver l'état
en attente de l'admission ou d'un reçu et éviter de faire
passer une cible tirée pour une route réalisable.

Reynolds retient une direction et la fait varier de façon
corrélée. Lemire sépare la génération de mots du tirage
d'index dans un intervalle, avec un rejet pour éviter le
biais. OMPL sépare l'échantillonnage d'une région but et la
recherche qui l'atteint. Ces références éclairent des
mécanismes différents. La locomotion et le confinement
restent soumis aux validations du monde hôte.
[Reynolds, Wander](https://www.red3d.com/cwr/steer/gdc99/) ·
[Lemire, tirage entier borné](https://arxiv.org/abs/1805.10941) ·
[OMPL, GoalSpace](https://ompl.kavrakilab.org/classompl_1_1base_1_1GoalSpace.html)

### Critères de fin

1. Définir les données et quotas publics, la reproductibilité
   promise, les limites et l'état de progression.
2. Qualifier la variation continue, les régions contraintes,
   le choix de destinations et les refus sans effet implicite.
3. Réaliser les propositions sur support et en volume avec
   les validations physiques et propriétaires existants.
4. Mesurer le travail et la mémoire, rejouer les régressions
   ciblées et documenter la couverture du catalogue.

### Prochaine action

Examiner les points d'extension du suivi, le résolveur de
région et le contrôle de confinement avant de choisir le
contrat de génération.
