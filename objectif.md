# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T85 — Coordonner deux itinéraires mixtes mobiles

### Contexte et exigences

U18, U19, U21 et U24 demandent une composition multi-agent commune
aux domaines avec des mouvements décrits par l'hôte. Le
[calendrier mixte](docs/studio.md#studio-mixed-group-transactions)
exécute un itinéraire sol–vol–sol avec des compagnons en maintien.
Le [lissage coordonné](docs/studio.md#studio-coordinated-mixed-smoothing)
construit les preuves sur les guides finaux. Le pilote mixte refuse
encore un groupe où un second corps demande une destination différente.

### P01 — Préparer chaque itinéraire puis admettre ses créneaux

Construire les itinéraires depuis les observations de chaque corps
et les soumettre au calendrier commun. Les phases, les ports et les
durées de chaque itinéraire restent ceux du guide validé. Traiter
l'attente comme un maintien prouvé au même temps physique, dans
le bon mode de contact. Un créneau engage uniquement des déplacements
dont l'exécution et les maintiens sont compatibles, sous un budget
cumulé et avec une autorité par corps. Les preuves périmées et les
reçus non résolus empêchent la suite de l'admission.

Une preuve uniquement aux extrémités manquerait des croisements en
cours de vol. Un contrôleur indépendant par itinéraire perdrait
l'admission commune. Tester d'abord la composition des itinéraires
entiers avec maintiens compatibles, puis qualifier les chevauchements
uniquement lorsque les traces et la grille temporelle les permettent.
La qualification concerne le simulateur Studio et les scènes fermées.
[Phillips et Likhachev, intervalles et maintiens sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Hönig et al., calendrier sous contraintes cinématiques](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Čáp et al., coordination de trajectoires](https://arxiv.org/abs/1409.2399)

### Critères de fin

1. Deux corps à destinations distinctes obtiennent et exécutent leurs
   itinéraires mixtes avec les ports et appuis attendus.
2. L'attente, la séparation et l'horloge commune sont vérifiées sur
   tout le créneau, et les reçus préservent les autorités.
3. Un conflit impossible à résoudre sous les créneaux autorisés ou
   une limite de ressources refuse sans effet partiel.
4. Rejouer les catégories de coordination mixte et les régressions
   directes sur Windows et Linux x64.

### Prochaine action

Auditer la représentation actuelle d'un créneau, qui associe le
premier guide à des maintiens. Définir la vue du calendrier sur deux
itinéraires, leurs durées et les preuves d'attente, en réutilisant
le propriétaire des routes et l'autorité déjà en place.
