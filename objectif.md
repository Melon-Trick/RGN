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

### Prochaine action

Tracer `state`, `expand` et `describe` dans JoinedMovementSource et
le passage de LoadedMovementRegion vers cette vue. Relever la
politique actuelle d'aller-retour pour les points et les garanties
nécessaires aux vecteurs. Préparer l'oracle indépendant du trajet
non cardinal avant de modifier le transport.
