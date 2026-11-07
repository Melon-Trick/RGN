# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T54 — Borner les preuves de séparation répétées

### Contexte et exigences

[T53](docs/studio.md#studio-slot-input-reuse) réduit la
préparation et les instantanés. La séparation représente
encore 2 088 des 3 194 crédits de navigation sur le croisement
Volume à trois. Les combinaisons d'un état peuvent partager
une trace ou une paire de choix. U02, U07 et U18 demandent
de préserver la preuve physique, les ressources et le même
service pour Ground et Volume.

### P01 — Identifier les sous-preuves qui dépendent d'un seul choix

Mesurer la part des extrémités, des enveloppes, du voisinage
et des subdivisions par paire dans le vérificateur existant.
Comparer le partage local de sous-preuves immuables à une
nouvelle vérification complète et à une table de toutes
les paires de choix. Cette dernière croît quadratiquement
avec le groupe et doit être bornée en travail et en mémoire.

Une sous-preuve réutilisable doit couvrir exactement l'état,
les corps, les traces, leurs versions, l'horloge, l'intervalle
et les marges. Les voisins indépendants, les engagements et
la couverture conservent leurs validations. La vérification
à l'admission et le règlement des reçus restent distincts.
[Standley, décomposition](https://trevorstandley.com/papers/Standley_AAAI10.pdf) ·
[Bohlin et Kavraki, contrôles à la demande](https://kavrakilab.rice.edu/publications/bohlin-kavraki2000path-planning-using.html) ·
[Hönig et al., exécution observée](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Attribuer le coût des contrôles sur le croisement T53 et
   sur un cas à voisin extérieur ou preuve incomplète.
2. Réduire un contrôle redondant sous quotas avec la même
   séparation et les mêmes résultats d'admission.
3. Vérifier l'invalidation, le quota, la couverture et le
   refus d'un mouvement en conflit. Comparer travail et pic.
4. Rejouer les régressions directes Windows/Linux et les cas
   modifiés sous ASan/UBSan.

### Prochaine action

Isoler dans le vérificateur commun la part des vérifications
de trace et celle des subdivisions de séparation. Mesurer
la réutilisation possible avant de choisir sa granularité.
