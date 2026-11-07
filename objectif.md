# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T55 — Qualifier des groupes physiques au-delà de trois membres

### Contexte et exigences

[T52](docs/studio.md#studio-automatic-subgroups) sait proposer
des sous-groupes sous quota. [T54](docs/studio.md#studio-single-pass-neighborhood)
réduit le coût de voisinage, mais le pilote physique Studio
reste limité structurellement à trois membres. U02, U07 et U18
demandent une coordination configurable et bornée. Les études
de coût sur trois membres ne qualifient pas l'échelle supérieure.

### P01 — Séparer la cardinalité du groupe et sa présentation

Auditer les identités, les vues d'inspection, les propriétaires
et les transactions qui imposent encore une paire ou un troisième
membre. Comparer une collection de membres sous quota à une
capacité statique supérieure et à plusieurs groupes indépendants.
Une capacité statique repousse la limite et impose une empreinte
aux scènes plus petites. Plusieurs groupes ne sont indépendants
que si leurs mouvements et maintiens restent séparés.

Réutiliser le calendrier, la preuve de groupe et les reçus
physiques. Garder un plafond de membres, de travail et de mémoire
explicite. Vérifier aussi le produit des états et le nombre de
propositions par fenêtre. Les résultats à grande échelle de ces
sources concernent leurs modèles et ne se transfèrent pas au
pilote à corps continus.
[Standley, décomposition](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Li et al., horizon glissant](https://arxiv.org/abs/2005.07371) ·
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Créer un groupe physique de cardinalité configurable
   au-delà de trois, sous les quotas du pilote.
2. Observer un sous-groupe qui avance, un maintien et des
   arrivées confirmées. Exercer un conflit et un reçu retardé.
3. Vérifier le refus sans effet sous quotas, l'ordre stable
   des identités et les régressions à deux et trois membres.
4. Comparer travail et pics sur au moins deux cardinalités,
   avec validation ciblée Windows/Linux et ASan/UBSan.

### Prochaine action

Lister les propriétaires et vues qui supposent actuellement
deux ou trois corps. Identifier la première frontière où la
cardinalité peut devenir explicite sans dupliquer les preuves
ou détacher le groupe de ses autorités.
