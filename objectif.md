# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25b — Céder le passage sur une preuve datée

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent une
cession de passage composable avec les mouvements
et l'évitement. YIELD adapte l'approche. GIVE_WAY
rend de l'espace à un agent prioritaire.
YIELD_UNTIL_CLEAR attend une preuve de libération.
Le noyau dispose d'observations bornées, de phases
physiques et de replis sous reçu. Le banc Paper
attend toujours l'acceptation de l'EULA.

### P01 — Séparer priorité, attente et admission

Comparer un signal explicite du propriétaire de
l'interaction, une préférence de vitesse issue
du voisinage et une réservation temporelle.
Identifier l'approche, la place d'attente ou de
dégagement et les conditions de libération.
Examiner un signal périmé, un espace d'attente
inaccessible, l'ordre entre deux agents et la
reprise après reçu inconnu ou déplacement externe.

SUMO définit les priorités par relation entre
trajectoires et distingue les positions d'attente.
SIPP explicite l'attente jusqu'à un intervalle
admissible. ORCA sépare la vitesse préférée et
les conditions de partage de l'évitement.
Ces mécanismes motivent les frontières du contrat.
Aucune nouvelle attribution de priorité ne peut
modifier un engagement physique à elle seule.
[SUMO, Junctions and Right-of-Way](https://sumo.dlr.de/docs/Networks/SUMO_Road_Networks.html#junctions_and_right-of-way) ·
[Phillips et Likhachev, SIPP](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf) ·
[Van den Berg et al., ORCA](https://gamma.cs.unc.edu/ORCA/publications/ORCA.pdf)

### Critères de fin

1. Définir les données de priorité, de dégagement,
   de preuve et de fraîcheur avec quotas publics.
2. Qualifier attente, dégagement, reprise et refus
   sans preuve ou sans mouvement admissible.
3. Observer le mouvement sur support et en volume
   via les propriétaires physiques et reçus existants.
4. Documenter les mesures et actualiser le catalogue.

### Prochaine action

Auditer les contrats de phase, de repli et de
couverture du voisinage avant de choisir les entrées.
