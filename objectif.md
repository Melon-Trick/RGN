# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T154 — Emplacements autour d'une cible et anneau de groupe

### Contexte et exigences

Les deux intentions encore différées dans le
[catalogue steering](docs/steering_coverage.csv) sont SURROUND
et ENCIRCLE. SURROUND choisit une place angulaire libre autour
d'une cible avec d'autres agents. ENCIRCLE maintient un anneau
réparti autour de cette cible. Le [service de formation](docs/kernel.md#formation-reference)
résout déjà des emplacements et des affectations révisés.
Il faut relier une sélection bornée et des observations réelles
à ces contrats, jusqu'à l'admission des mouvements.

### Décisions à éprouver

Déclarer le plan, le rayon, le repère de la cible et les
emplacements admissibles. Explorer une sélection déterministe
sur occupation observée sous quota. Comparer avec les affectations
de formation existantes et réutiliser leur résolution du point
et de sa vitesse. Le choix d'une place libre est une proposition
liée à sa révision. L'admission et le suivi conservent les
propriétaires actuels et vérifient les trajectoires du groupe.
L'anneau doit conserver des places distinctes et une répartition
angulaire pendant le mouvement du centre ou du repère.

Un choix basé seulement sur l'angle du demandeur peut envoyer
deux agents vers le même emplacement. Un contrôleur de poursuite
cyclique autonome demande des hypothèses de communication et de
dynamique différentes. Une répartition géométrique ne garantit
pas la séparabilité des mouvements. Distinguer les preuves de
géométrie, d'occupation et de séparation continue.

Premier lot. Le sélecteur lit une liste de places ordonnée
par identifiant et la table d'affectations de la même révision.
Il vérifie le volume d'arrivée en traduisant l'enveloppe observée
du corps avec une marge explicite et une arithmétique extérieure.
La requête de comptage du voisinage suffit à détecter une
occupation, sans tableau temporaire. Une couverture manquante
interrompt la sélection. Une proposition peut être invalidée
par une nouvelle observation ou affectation. L'hôte sérialise
la publication des affectations. Le sélecteur ne réserve ni
trajet ni volume et ne délivre pas d'autorité.

Pour l'anneau, l'hôte fournit trois décalages équidistants
dans le repère et publie leurs affectations. Le banc déplace
le centre et tourne le repère par phases coordonnées de repos
à repos. Le contrôle de groupe balaie les trois trajectoires
avant effet. L'oracle des reçus vérifie le centre interpolé,
les distances égales et le refus d'un échange qui se croise.

[Franchi, Stegagno et Oriolo, encerclement d'une cible 3D](https://arxiv.org/abs/1307.7170) ·
[Sepulchre, Paley et Leonard, phases relatives et anneaux](https://collaborate.princeton.edu/en/publications/stabilization-of-planar-collective-motion-all-to-all-communicatio/) ·
[Marshall, Broucke et Francis, poursuite cyclique](https://www.control.utoronto.ca/~broucke/Webpapers/MarBroFra-TAC49-11-2004.pdf).

### Validation et prochaine action

Auditer les résolveurs d'emplacement, l'index de voisinage et
les propriétaires de coordination. Isoler le contrat manquant
pour sélectionner et vérifier une place libre. Qualifier la
disponibilité, la contention, la saturation et la révision
avant effet. Exercer un anneau à plusieurs corps en Ground et
Volume avec un centre ou un repère en mouvement et des reçus.
Conserver les refus physiques et le freinage du groupe.
Mettre à jour les deux intentions du catalogue sur preuves.
