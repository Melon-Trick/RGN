# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T39 — Qualifier les pas décimaux du freinage coordonné

### Contexte et exigences

La [reprise T38](docs/studio.md#coordinated-deviation-recovery) arrête
et replanifie deux corps sous les mêmes budgets. Les deux scènes
utilisent un pas physique configuré de 0,125 s. En Volume avec
l'ancien pas de 0,05 s, une différence d'arrondi entre les intervalles
locaux et l'horloge observée provoque `numericRange` avant freinage.
U02 et U07 demandent un arrêt sûr et peu coûteux avec des paramètres
usuels. La preuve doit porter sur les intervalles réellement appliqués.

### P01 — Ancrer le freinage et les preuves à un intervalle commun

Auditer les conversions du créneau, du temps du freinage et de
l'horloge publiée dans ForceGroup. Comparer une origine commune
et des différences conservatrices à une grille de ticks entiers.
Une grille implique la conversion des durées hôtes et le refus de
certaines fenêtres. Une simple tolérance risque de laisser une tranche
de mouvement hors preuve. Privilégier la réutilisation des bornes
d'arrondi existantes et un intervalle physique commun, sans contourner
la limite du créneau, le contrôle de séparation ou les reçus.

Goldberg décrit les effets de représentation et de soustraction.
Ogita, Rump et Oishi fournissent des transformations avec résidu.
Shewchuk montre comment préserver des décisions géométriques sous
arrondi. Ces références motivent la comparaison des représentations,
avec une qualification propre aux horloges et trajectoires de RGN.
[Goldberg](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) ·
[Ogita, Rump et Oishi](https://epubs.siam.org/doi/10.1137/030601818) ·
[Shewchuk](https://www.cs.cmu.edu/~quake/robust.html)

### P02 — Intervalle appliqué après interruption de tous les membres

Le test Volume T38 à 0,05 s reproduit `numericRange` avant le
premier freinage. Quand tous les membres s'arrêtent, borner le
prochain instant par addition dirigée sur l'horloge observée.
Vérifier la différence exacte de ce pas, puis employer le même
intervalle pour le freinage et l'application. Le suffixe prouvé
reste borné par le créneau et la preuve est refaite avant chaque effet.
Les bornes existantes de la trajectoire couvrent l'arrondi du suffixe.

Un pair qui poursuit son mouvement nominal doit conserver la
correspondance exacte entre son polynôme et son pas physique.
Le cas mixte garde donc le contrôle existant. Le passage à une grille
entière modifierait la représentation de tous les modèles et la
tolérance seule ne bornerait pas l'effet. Les trois sources de P01
motivent le calcul dirigé et la vérification de la différence.

### Critères de fin

1. Reproduire le refus à 0,05 s puis qualifier le freinage et la reprise
   depuis les arrêts observés avec ce pas et celui du banc T38.
2. Exercer une horloge translatée, un arrêt proche de la fin du créneau
   et le refus avant effet si aucun pas positif dans la borne ne peut
   être représenté ou si la preuve physique échoue.
3. Vérifier le temps monotone et commun, le règlement des reçus et
   les budgets sur les mêmes conducteurs. Rejouer les contrats directs
   d'arrêt groupé et les cas Ground et Volume de T38.

### Prochaine action

Rejouer la fixture Volume de T38 à 0,05 s. Séparer dans le diagnostic
l'échéance globale, l'intervalle nominal local et l'intervalle physique.
Identifier le point de conversion commun avant de modifier la transaction.
