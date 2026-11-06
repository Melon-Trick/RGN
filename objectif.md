# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T25e — Dépasser et s'insérer dans un flux

### Contexte et exigences

U02, U03, U04, U06, U07 et U19 demandent des
préférences multi-agent composables sous contrôle
physique. OVERTAKE concerne le dépassement d'un
agent plus lent. MERGE concerne l'insertion dans un
flux existant et l'ajustement de vitesse. Le noyau
dispose d'observations du voisinage, de QUEUE,
des côtés de passage, de guides de voie datés et
d'une autorité qui contrôle les commandes et les
reçus.

### P01 — Distinguer l'intérêt d'une manœuvre et sa faisabilité

Comparer la préférence réactive fondée sur le seul
prédécesseur, le calcul d'une ouverture entre corps
observés et une admission par permis dans un
créneau explicite. Identifier l'information nécessaire
sur le corps à dépasser, les voisins en tête et en
queue de l'ouverture, le repère et les capacités de
freinage. Conserver les contrôles ordinaires de
couverture, de mouvement et de repli.

MOBIL sépare l'intérêt d'un changement de voie de
son effet sur le freinage des voisins. Milanés et
Shladover mesurent l'effet d'une insertion dans un
flux de véhicules à vitesses réglées. L'expérience
FHWA compare les insertions avec ou sans assistance
de vitesse. Ces travaux orientent les conditions
d'observation et les cas à éprouver. Leurs modèles
routiers ont des hypothèses propres et les corps RGN
gardent leurs contrats hôtes.
[Kesting et al., MOBIL](https://www.mtreiber.de/publications/MOBIL_TRB.pdf) ·
[Milanés et Shladover, Handling Cut-In Vehicles](https://doi.org/10.1080/15472450.2015.1016023) ·
[FHWA, Merging Behavior](https://www.fhwa.dot.gov/publications/research/safety/16057/index.cfm)

### Critères de fin

1. Documenter le contrat de proposition, les limites,
   la relation entre ouverture et observation, et le
   passage à l'admission physique.
2. Qualifier le dépassement d'un corps plus lent et
   la réinsertion après dégagement du corps entier.
3. Qualifier l'ajustement à un flux puis une insertion,
   ainsi que le refus d'une ouverture insuffisante
   ou périmée.
4. Vérifier sur support et en volume le contrôle du
   corps, la conservation de l'autorité et le repli.
5. Documenter les mesures et actualiser le catalogue.

### Prochaine action

Auditer QUEUE, PASS_LEFT/PASS_RIGHT, les observations
de population et les permis pour choisir les primitives
partagées de l'approche et du retour dans la voie.
