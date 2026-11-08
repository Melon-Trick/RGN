# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T162 — Cession de passage observée en C et Java

### Contexte et exigences

[T25b](docs/kernel.md#observed-yield) qualifie les décisions de
cession, refuge et reprise en C++. [T161](docs/build.md#local-queue-binding)
rend déjà composable le guidage de file depuis Java. U02, U06 et U25
demandent le même accès au contrat de cession. Un voisin extérieur
à l'interaction peut encore retenir la reprise.

### Décisions à éprouver

Exposer le calcul natif sur le snapshot existant. L'hôte transmet les
corps, la zone, le mode, la révision d'interaction, l'observation
courante et ses limites. Renvoyer l'action et les données de guidage
par valeur, avec les compteurs de décision. Réutiliser le comptage
borné de voisinage à la libération et conserver les modes et actions
comme ensembles fermés. Rejouer l'admission physique avec les
services existants et l'autorité de l'hôte.

Un score de distance ne prouverait pas la couverture de la zone.
Une réservation de créneau demanderait un autre contrat
d'admission. L'approche et le refuge restent des préférences
de mouvement. La reprise autorise le retour au guidage après
la frontière de phase et sa vérification, sous l'horizon promis
par le snapshot. Elle ne publie aucun effet.
[SUMO](https://sumo.dlr.de/docs/Networks/SUMO_Road_Networks.html) ·
[Phillips et Likhachev](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[van den Berg et al.](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf).

### Validation et prochaine action

Comparer approche, refuge, maintien et reprise avec le noyau.
Vérifier le refuge invalide, la couverture, la fraîcheur et
le travail restant. Tester un voisin indépendant qui retarde
la reprise, puis raccorder le guidage retourné à une phase
physique. Rejouer les contrats natifs, C et Java ciblés et
le paquet installé sous Windows et Linux x64.
