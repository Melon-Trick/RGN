# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T60 — Raccorder les sources de mouvement en repères non cardinaux

### Contexte et exigences

U18 et U21 demandent un noyau commun aux domaines 2D, 2,5D et 3D,
avec repères et unités déclarés. Le [raccord cardinal](docs/kernel.md#mixed-frame-movement)
transporte déjà les positions et les vitesses dans JoinedMovementSource.
Les fenêtres régionales réutilisent cette vue. Les deux propriétaires
acceptent aujourd'hui les permutations signées et une translation.
La tâche couvre les changements rigides de repère des sources.
L'orientation animée des hitboxes relève du modèle physique.

### P01 — Comparer les représentations et borner leurs erreurs

Auditer un repère direct à axes orthonormés, un quaternion unitaire
converti une fois et l'adaptation de chaque source par son hôte.
Les deux représentations rigides permettent le même transport.
La validation des axes ou la normalisation du quaternion doit se
faire à la construction. Une conversion par source multiplierait
les conventions de positions et de vitesses. La proposition à
vérifier est une valeur validée partagée par le raccord direct et
régional, avec une politique d'erreur explicite pour les doubles
et la voie exacte existante pour les axes cardinaux. La géométrie
physique et les bornes régionales restent dans le repère commun.
[LaValle](https://lavalle.pl/planning/ch3.pdf) ·
[Drake](https://drake.mit.edu/doxygen_cxx/classdrake_1_1math_1_1_rotation_matrix.html) ·
[Shewchuk](https://people.eecs.berkeley.edu/~jrs/papers/robustr.pdf)

### P02 — Préparer une rotation propre une fois par vue

La rotation générale accepte un quaternion fini non nul. La
construction réduit ses composantes avant de calculer le carré de
la norme, puis garde la matrice. Une permutation signée garde son
calcul exact. La vue applique le même transport à `state`, `expand`
et `describe`. Deux limites explicites contrôlent les erreurs
d'aller-retour en coordonnées locales, pour la position et pour
la vitesse. Le contrôle mesure des résultats binary64. Le monde
continue de valider la trajectoire et les enveloppes communes.

Une matrice fournie par l'hôte demanderait une politique
d'orthonormalité à l'entrée. Calculer la rotation directement
depuis le quaternion économiserait des coefficients retenus et
ajouterait du calcul à chaque transport. Ici les vues gardent une
matrice par source. La fenêtre régionale retient les baux et la vue
possède le repère, ce qui évite de conserver une deuxième copie.
Le chemin cardinal conserve ses limites antérieures. Les sources
de P01 motivent la convention de rotation, la vérification des
repères et la distinction entre calcul flottant et géométrie exacte.

### Critères de fin

1. Vérifier un trajet Ground–Volume avec un repère non cardinal et des
   vitesses non nulles aux jonctions, sous une seule autorité physique.
2. Qualifier une fenêtre régionale dans le même contrat. Vérifier que
   la validation physique utilise les positions et enveloppes communes.
3. Vérifier le refus des repères invalides, d'une erreur numérique au-delà
   de la borne et d'un obstacle après conversion. Comparer les coûts au
   raccord cardinal dans le même corpus.
4. Rejouer les cas ciblés et leurs régressions directes sur Windows
   et Linux, avec ASan/UBSan sur Linux.

### Validation

Les [preuves T60](docs/kernel.md#noncardinal-movement-frames) couvrent
les quatre critères. Les deux trajets utilisent les mêmes états
physiques aux jonctions. Les 69 tests natifs et les 63 tests Studio
ciblés passent sur chaque OS, ainsi que les six cas instrumentés
et les deux consommateurs SDK.
