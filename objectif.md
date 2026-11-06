# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T20d : coordonner un freinage avec des phases qui continuent

### Contexte et exigences

U02, U03, U07 et U19 demandent de composer des mouvements et des
contraintes propres à chaque agent. [D65](docs/kernel.md#coordination-group-lifecycle)
mêle les avances et les demandes d'arrêt à l'endpoint.
[D99](docs/kernel.md#coordination-group-braking) qualifie le
remplacement anticipé de tout un groupe à une frontière commune.
[D100](docs/kernel.md#coordination-permit-revocation) sépare le
retrait d'un permis et la fin physique de sa protection.
Un membre doit pouvoir choisir un freinage quand d'autres doivent
continuer leur phase, sous une preuve commune de leurs occupations.

### Travail et critères de fin

1. Auditer les traces engagées et le pas de groupe. Identifier une
   frontière commune à laquelle l'hôte connaît la branche et le
   reçu de chaque membre. Définir la durée de protection et ce que
   le membre arrêté doit encore maintenir.
2. Raccorder la validation continue d'une combinaison explicite de
   branches nominales et de freinages, avec le corps, le maintien,
   les acteurs externes et les quotas existants. Préserver la
   publication atomique et les reçus individuels. Refuser une
   combinaison dont les traces ne couvrent pas la même échéance.
3. Qualifier trois à cinq catégories ciblées. Inclure des vitesses
   et des instants d'arrêt différents, un conflit qui n'existe que
   dans la combinaison, une couverture périmée ou insuffisante et
   la réconciliation d'un membre. Vérifier les effets observés et
   les ressources sous Windows, Linux et ASan/UBSan.

### Sources à confronter

- La possibilité de s'arrêter dépend de la dynamique du système
  et des obstacles. [Fraichard et Asama](https://doi.org/10.1163/1568553042674662).
- Les événements et les marges temporelles rendent les dépendances
  explicites à l'exécution. [Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf).
- La séparation dépend des trajectoires réellement engagées pendant
  une publication. [Kondo et al.](https://arxiv.org/abs/2303.06222).

### Prochaine action

Comparer le pas nominal D65 et la transaction de freinage D99.
Relever où conserver le maintien et la protection d'un membre
arrêté pendant les pas des autres, avec les propriétaires existants.
