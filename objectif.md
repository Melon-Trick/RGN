# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T156 — Anneau coordonné via le binding Java

### Contexte et exigences

[T154](docs/kernel.md#formation-ring-placement) qualifie un anneau Ground
et Volume en C++. [T155](docs/build.md#formation-slot-binding) raccorde
l'affectation en Java à la préparation physique individuelle. U02, U06 et
U25 demandent la composition de groupe et la parité depuis l'API Java.
Il reste à prouver la chaîne du repère observé jusqu'aux reçus du groupe.
La résolution individuelle actuelle convertit toute la table en O(A)
pour A acteurs. Mesurer son coût dans le parcours avant de faire évoluer
la frontière du binding.

### Décisions à éprouver

Composer trois corps, un snapshot par échantillon, des emplacements
d'hôte et la preuve continue existante. Préparer chaque phase à partir
de la cible attribuée, puis confier les débuts et avances aux propriétaires
et aux preuves de groupe. L'hôte observe et règle chaque reçu avant de
faire avancer le repère. Utiliser les parcours Ground et Volume du
contrat natif comme référence pour la géométrie et les invariants.

La poursuite cyclique et le contrôle décentralisé pourraient stabiliser
une formation sous leurs hypothèses de locomotion et de communication.
Ici les corps et trajectoires viennent de l'hôte et la preuve de séparation
porte sur le balayage proposé à chaque admission. Le banc couvre un
anneau synchronisé autour d'un repère connu. L'estimation autonome du
centre et la convergence depuis une configuration arbitraire restent
des problèmes distincts. [Franchi, Stegagno et Oriolo](https://arxiv.org/abs/1307.7170) ·
[Sepulchre, Paley et Leonard](https://collaborate.princeton.edu/en/publications/stabilization-of-planar-collective-motion-all-to-all-communicatio/) ·
[Marshall, Broucke et Francis](https://www.control.utoronto.ca/~broucke/Webpapers/MarBroFra-TAC49-11-2004.pdf).

### Validation et prochaine action

Auditer les entrées de preuve de groupe et leur raccord à une phase
locale préparée depuis Java. Comparer Ground et Volume, suivre les
distances entre trois corps et les reçus, puis introduire un croisement
entre deux trajectoires et un snapshot périmé. Mesurer les crédits et
octets de conversion pour la résolution du groupe. Rejouer les
contrats C et Java directement touchés et le paquet installé sur
Windows et Linux x64.
