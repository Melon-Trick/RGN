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

### P02 — Composer la cession avec la preuve de couverture existante

L'hôte publie la relation de priorité, le corps qui cède
et la zone de conflit sous une révision. YIELD approche
une place d'attente. GIVE_WAY approche un refuge.
YIELD_UNTIL_CLEAR prépare un maintien. Les places
déclarées laissent la zone hors du gabarit à l'arrêt.
La préparation de mouvement contrôle la trajectoire,
les contacts et le repli sous l'autorité existante.

Après le signal de libération, la zone est élargie
par les bornes de déplacement et de gabarit de la
population préparée. Une requête de comptage sans
sortie refuse une reprise quand un corps pourrait
occuper cette zone sur l'horizon demandé. Une
couverture incomplète ou une observation périmée
empêche également la reprise. Le résultat rend la
main au guidage à la frontière de phase. Le builder
continue d'exiger le règlement de la commande en cours.

SUMO motive les places d'attente et la priorité
déclarée. SIPP motive la vérification d'une fenêtre
de temps et ORCA fournit les bornes de la population.
Une préférence sans couverture pourrait confondre
absence de données et passage libre. Une réservation
de passage demanderait une admission coordonnée.
Le comptage conservatif peut retarder la reprise
près de la zone. La mémoire locale reste O(1) et
les quotas de la requête restent explicites.

### Critères de fin

1. Définir les données de priorité, de dégagement,
   de preuve et de fraîcheur avec quotas publics.
2. Qualifier attente, dégagement, reprise et refus
   sans preuve ou sans mouvement admissible.
3. Observer le mouvement sur support et en volume
   via les propriétaires physiques et reçus existants.
4. Documenter les mesures et actualiser le catalogue.

### Validation

Les 30 tests ciblés passent sous Windows et Linux.
Les quatre nouveaux scénarios passent sous ASan/UBSan.
Les parcours Ground et Volume confirment approche,
dégagement, attente et reprise après le reçu. Ils
mesurent 17 crédits de décision et 22 pas physiques.
Le [contrat](docs/kernel.md#observed-yield) décrit le
refus sur couverture manquante et les limites de la
preuve conservatrice. Le catalogue est actualisé.

### Prochaine action

Commiter la cession qualifiée et passer aux
préférences de côté.
