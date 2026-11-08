# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T161 — Suivi de file locale en C et Java

### Contexte et exigences

[T25a](docs/kernel.md#local-queue) qualifie la file locale en C++.
Le noyau résout le lien entre un agent et son prédécesseur à partir
d'un ordre publié et d'un snapshot. Le binding ne permet pas encore
de composer cette préférence avec les phases physiques. U02, U05,
U06 et U25 demandent l'accès Java au même contrat avec un coût borné.

### Décisions à éprouver

Emprunter le snapshot natif. Transporter le rang, les révisions de
l'ordre et de la population, l'observation, l'axe hôte et les limites.
Le noyau n'utilise que les indices du corps et de son prédécesseur.
Étudier une vue scalaire révisée de cette paire qui réutilise les
validations et le calcul existants. Conserver le coût O(1) de
résolution dans le binding. Renvoyer la préférence de vitesse et
sa limite terminale ensemble. La tête conserve son guidage.

Copier l'ordre entier pour chaque corps augmenterait le coût du
transport. Choisir un voisin par distance changerait de prédécesseur
à proximité d'une autre file. La preuve de mouvement continue utilise
le snapshot entier, avec les limites du profil. Le noyau de steering
consomme l'ordre publié et le repère local de l'hôte. Les changements
d'ordre et l'admission restent sous la responsabilité de l'hôte.
[Reynolds](https://www.red3d.com/cwr/steer/LeaderFollow.html) ·
[Treiber et al.](https://arxiv.org/abs/cond-mat/0002177) ·
[Seyfried et al.](https://arxiv.org/abs/physics/0506170).

### Validation et prochaine action

Comparer la vue complète et la vue de paire pour une tête et un suiveur.
Tester l'ordre périmé, un prédécesseur invalide ou sans vitesse, la
limite de travail et la constance des octets transportés. Raccorder
la consigne et sa limite terminale à la préparation d'une phase.
Rejouer les tests natifs de file, les contrats C touchés et le paquet
Java sous Windows et Linux x64.
