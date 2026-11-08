# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T132 — Réduire le coût des propositions de mouvement Ground

### Contexte et exigences

[T131](docs/studio.md#studio-long-regional-group) stabilise la résidence
physique sur 32 passages à huit corps. Les compteurs imputent 89,4 % des
crédits de navigation Ground à la construction du détail. Le profil CPU
Debug fait aussi apparaître une branche de `ProposalIndex::walk` à
32,62 % de poids inclusif, avec des trames manquantes. U05, U07, U08 et
U09 demandent de réduire le coût sans affaiblir les refus ou la fidélité
des propositions. Le poids inclusif du parcours comprend les rappels et
ne justifie pas à lui seul de modifier Recast ou l'arbre.

### P01 — Distinguer l'index, les choix et la validation

Mesurer le parcours existant avec les entrées de T131 et un oracle
natif de propositions. Séparer les boîtes visitées, les états testés,
les choix offerts et les appels de validation. Utiliser un puits de
mesure qui consomme les mêmes offres sans la physique et rejouer le
même chemin avec la physique pour identifier le propriétaire du coût.
Garder la télémétrie dans le banc ou dans le rapport de travail déjà
possédé si elle ne crée aucun état par candidat. Vérifier la qualité
des piles avant d'utiliser un poids CPU comme preuve.
[Gregg, poids inclusifs d'un FlameGraph](https://www.brendangregg.com/flamegraphs.html) ·
[Kalibera et Jones, répétitions et variabilité](https://kar.kent.ac.uk/33611/) ·
[Guttman, recherche par boîtes englobantes](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf).

### P02 — Conserver l'ordre et les limites du contrat Ground

Évaluer une simplification du parcours ou un élagage conservateur
sur le poste mesuré. Les deux sens doivent conserver l'ordre des IDs,
les actions, les offres aux bornes de portée et les refus de révision,
de portée numérique et de ressources. Le test exact du modèle reste
commun. Le quota couvre le travail réellement effectué et aucun cache
par arête ou par acteur ne doit être ajouté. Un nouvel index trié ou
des voisinages matérialisés obligeraient à retrouver l'ordre canonique
et augmenteraient la résidence. Tester d'abord une amélioration locale
avec la représentation partagée de T65. Écarter les variantes sans
gain reproductible et documenter leur coût.
[Bentley, recherche spatiale](https://cs.wmich.edu/gupta/teaching/cs6310/lectureNotes_cs6310/kdtree-bentley.pdf) ·
[Guttman, filtrage par boîtes](https://www.cs.princeton.edu/courses/archive/fall08/cos597B/papers/rtrees.pdf) ·
[Kalibera et Jones, comparaison expérimentale](https://kar.kent.ac.uk/33611/).

### Critères de fin

1. Rejouer les mêmes propositions entrantes et sortantes avec un
   oracle linéaire. Exercer les ancres partagées, la portée à la
   frontière, les étendues numériques et les refus de quota ou de
   fraîcheur.
2. Comparer avant et après le parcours seul et le trajet avec validation,
   à offres et géométrie égales. Rapporter travail, mémoire et temps.
   Garder uniquement une amélioration vérifiée ou documenter le poste
   prioritaire si le parcours lui-même ne domine pas.
3. Rejouer sous Windows et Linux les contrats Ground directement
   concernés et le groupe régional T131. Exercer les catégories natives
   instrumentées et documenter les limites de la mesure.

### Prochaine action

Lire l'oracle de `rgn.ground-proposal-contracts` et établir la mesure
séparée avant de modifier `ProposalIndex`.
