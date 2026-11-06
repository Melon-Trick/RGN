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

### P02 — Proposer à partir d'une graine et d'un index explicites

Le générateur calculera un mot à partir de la graine et de
l'index, sans état global ni allocation. Le résultat contient
l'index suivant, que l'appelant conserve après règlement de
l'autorité existante. Un refus ou un reçu inconnu ne valide
aucune progression du tirage. Deux graines n'établissent pas
une garantie statistique d'indépendance entre agents.

WANDER fera varier une direction connue dans un arc plan ou
un cône 3D d'ouverture configurable, et fournira la consigne
existante MOVE_DIRECTION. ROAM lui associera la limite
continue de l'hôte, jusque pendant son repli. Cette
composition peut refuser près de la frontière. L'hôte reste
responsable du choix explicite du prochain essai.
RANDOM_POINT tirera un index dans une liste datée. Le
générateur charge un crédit par mot et publie uniquement le
point choisi, dont la recherche vérifie l'accessibilité.

L'arc conserve une direction cohérente, contrairement à un
nouveau cap arbitraire à chaque pas. Le cône utilise
l'échantillonnage par angle solide de PBRT. Le calcul entier
reprend la permutation et l'incrément de SplitMix64 avec
un état indexé. Le rejet avant modulo évite de privilégier
certains indices. Le choix entier est reproductible à
entrées identiques. Les fonctions trigonométriques ne
promettent pas une égalité bit à bit entre plateformes.
Le plan et le volume coûtent respectivement un et deux
crédits. Le choix de point coûte O(D) pour D tirages, borné
par le budget. Tous conservent O(1) d'état, hors liste,
recherche et mouvement.
[PBRT, échantillonnage de directions](https://pbr-book.org/4ed/Sampling_Algorithms/Sampling_Multidimensional_Functions) ·
[Vigna, référence SplitMix64](https://prng.di.unimi.it/splitmix64.c) ·
[Steele et al., Fast Splittable Pseudorandom Number Generators](https://doi.org/10.1145/2714064.2660195)

### Critères de fin

1. Définir les données et quotas publics, la reproductibilité
   promise, les limites et l'état de progression.
2. Qualifier la variation continue, les régions contraintes,
   le choix de destinations et les refus sans effet implicite.
3. Réaliser les propositions sur support et en volume avec
   les validations physiques et propriétaires existants.
4. Mesurer le travail et la mémoire, rejouer les régressions
   ciblées et documenter la couverture du catalogue.

### Validation

Les 26 tests ciblés passent sous Windows et Linux. Les
cinq catégories nouvelles passent sous ASan/UBSan. La
qualification mesure un et deux mots par proposition
selon la dimension et 16 octets pour la graine et l'offset.
Le refus de ROAM déclenche le repli de l'autorité déjà
engagée. Le reçu d'arrêt confirme le confinement du point
de référence. Les essais RANDOM_POINT observent l'arrivée
des points accessibles et le refus des autres sans
substitution. [Résultat et limites](docs/kernel.md#steering-exploration)

### Prochaine action

Commiter l'exploration qualifiée et passer aux préférences
du voisinage local.
