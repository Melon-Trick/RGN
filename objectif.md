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

### P02 — Ordre logique et temps physique par itinéraire

Dans une scène fermée, un créneau logique choisit un seul guide
entier. La somme des durées des guides terminés donne le début
physique du créneau. Les phases du guide choisi fixent les
intervalles de vérification et des maintiens. Le calendrier peut
donc essayer l'autre ordre si une pose d'attente bloque un port,
sans allonger les trajets ni changer l'ordonnanceur natif.
Une attente globale sans changement de pose n'améliore aucun
ordre dans ce modèle fermé. Les chevauchements en vol demandent
une grille commune différente et restent à qualifier.

La préparation garde un seul jeu de maintiens pour le créneau
examiné. Avant publication, les poses et l'horloge observées sont
vérifiées. Un maintien qui a changé impose une nouvelle preuve
depuis l'observation. Les propriétaires persistent pendant toutes
les phases du créneau. Chaque corps doit avoir rendu son reçu
terminal avant le prochain créneau. Une durée fixe commune aurait
imposé des phases de remplissage. Une preuve par phases indépendantes
perdrait la continuité du corps entre les ports. Les sources de P01
motivent l'attente prouvée, les durées physiques et l'ordre des trajets.

### Critères de fin

1. Deux corps à destinations distinctes obtiennent et exécutent leurs
   itinéraires mixtes avec les ports et appuis attendus.
2. L'attente, la séparation et l'horloge commune sont vérifiées sur
   tout le créneau, et les reçus préservent les autorités.
3. Un conflit impossible à résoudre sous les créneaux autorisés ou
   une limite de ressources refuse sans effet partiel.
4. Rejouer les catégories de coordination mixte et les régressions
   directes sur Windows et Linux x64.

### Validation et prochaine action

Les cinq catégories à deux itinéraires et les régressions ciblées
passent dans les 51 CTests de chaque plateforme Windows et Linux x64.
Les cinq catégories et deux régressions passent sous ASan et UBSan
Linux. Le contrôle graphique direct confirme l'aller-retour avec
lissage du profil existant à un corps mobile sur les deux plateformes.
Archiver la qualification dans `docs/studio.md`, puis ouvrir la tâche
de coordination mixte simultanée.
