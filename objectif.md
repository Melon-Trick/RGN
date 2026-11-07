# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T52 — Proposer des sous-groupes automatiquement sous quota

### Contexte et exigences

[T51](docs/studio.md#studio-bounded-subgroups) valide une liste
de propositions déclarées et un trajet Volume plus court.
Le pilote appelle encore le calendrier avec une liste vide
dans ses scénarios habituels. U02 et U07 demandent de rendre
cette composition accessible sans obliger l'hôte à connaître
d'avance l'ordre de passage.

### P01 — Comparer une politique bornée aux propositions déclarées

Évaluer une génération déterministe de propositions à partir
des routes et des conflits observables sous un quota explicite.
Réutiliser l'identité de créneau et les preuves T51. Les
propositions servent à la recherche. Le mouvement et le maintien
restent soumis à l'admission physique complète et aux reçus.

Comparer l'ordre individuel, les sous-groupes déclarés et une
sélection automatique bornée sur les mêmes scènes. Une recherche
exhaustive des ensembles ferait croître les essais trop vite.
Comparer une génération bornée par cardinalité à une sélection
informée par les conflits. Une sélection tronquée peut perdre
des solutions. Distinguer l'épuisement de la politique d'une
preuve d'impossibilité sur toutes les combinaisons.
[Standley](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Li et al.](https://arxiv.org/abs/2005.07371) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

LaCAM explore les successeurs progressivement et M* limite
l'expansion couplée aux interactions. Ces deux approches
travaillent sur des graphes et ne fournissent pas la preuve
physique du déplacement ou du maintien propre à RGN.
[Okumura, LaCAM](https://arxiv.org/abs/2211.13432) ·
[Wagner et Choset, M*](https://people.ucsc.edu/~dmilutin/IROS/Book/Wagner_Choset.pdf)

### Critères de fin

1. Produire des propositions reproductibles dans les limites
   de travail et de mémoire configurées.
2. Exécuter des parcours où elles changent le créneau admis,
   avec les mêmes validations et reçus que T51.
3. Exposer les cas de couverture incomplète, de conflit,
   de quota et de révision périmée.
4. Comparer la qualité du calendrier, le travail et le pic
   mémoire aux références. Rejouer les régressions directes.

### Prochaine action

Identifier où les routes préparées et les limites de
séparation sont disponibles ensemble. Mesurer le coût
d'une politique de proposition sur le corpus T51 avant
d'élargir sa cardinalité.
