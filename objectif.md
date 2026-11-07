# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T53 — Éviter les préparations physiques redondantes par état

### Contexte et exigences

[T52](docs/studio.md#studio-automatic-subgroups) propose des
sous-groupes sous quota. Sur le croisement Volume, elle obtient
deux créneaux comme la liste déclarée mais consomme 1 269
crédits de navigation supplémentaires. Pour chaque proposition,
le pilote reconstruit le même instantané d'observations du même
état et prépare de nouveau les phases individuelles communes.
U02, U07 et U18 demandent de préserver séparation et maîtrise
des ressources.

### P01 — Comparer la préparation à la demande à un partage local

Attribuer le coût des propositions supplémentaires aux phases,
à l'instantané et à la séparation. Évaluer un partage limité à
un état du calendrier, avec révision, corps, mouvement, horloge
et progression identiques. Comparer calcul à la demande, préparation
anticipée de tous les choix et mémorisation paresseuse sous plafond.
Le partage local peut réduire le travail au prix d'une résidence
plus longue. Une table couvrant toute la recherche augmente la
rétention et complexifie l'invalidation.

Le partage concerne la préparation des entrées. Une combinaison
différente conserve sa preuve de séparation. L'admission utilise
toujours les observations fraîches et les reçus existants.
[Standley, décomposition des actions jointes](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Bohlin et Kavraki, contrôles physiques à la demande](https://kavrakilab.rice.edu/publications/bohlin-kavraki2000path-planning-using.html) ·
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Mesurer les coûts séparés sur le banc T52 et sur un
   parcours de régression à choix réduit. Si l'écart de CPU est
   mesurable, capter un profil borné dans l'arbre de test existant.
2. Réduire la préparation redondante sous un plafond de mémoire
   et de travail explicite. Comparer le coût total et les pics.
3. Vérifier qu'un nouvel état, une nouvelle révision ou un quota
   ne peut réutiliser une preuve périmée. Conserver la séparation
   de la combinaison, les reçus et l'arrivée observée.
4. Rejouer les contrats ciblés Windows/Linux et les cas
   modifiés sous ASan/UBSan.

### Prochaine action

Identifier la durée de vie des observations et des phases
pendant une expansion. Comparer leur coût de construction à
celui des contrôles de séparation avant de choisir la frontière
du partage.
