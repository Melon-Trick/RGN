# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T45 — Interrompre un passage régional simultané

### Contexte et exigences

[T44](docs/studio.md#studio-regional-joint-transaction) règle les
passages régionaux simultanés au sol et en vol. Le
[freinage T39](docs/studio.md#coordinated-braking-clock) synchronise
deux corps à l'intérieur d'un créneau local.
[T43](docs/studio.md#studio-regional-closure) maintient un pair
pendant l'arrêt régional et reprend depuis les états confirmés.
U02, U07 et U08 demandent de composer l'arrêt avec le créneau
commun, les baux régionaux et la continuité vers les destinations.

### P01 — Préparer les deux arrêts sur une horloge commune

Comparer l'avance jusqu'à la prochaine jonction au freinage
conjoint à partir des états observés. L'avance suppose que le
mouvement nominal reste certifié jusqu'à cette jonction. Le freinage
nécessite un balayage complet de chaque corps et une preuve de
séparation jusqu'à leur repos commun. La première tranche couvre
un retrait du passage sous une couverture physique encore valide.

Réutiliser `ForceGroup` et les autorités engagées. Les fenêtres
restent empruntées jusqu'au règlement des reçus. Depuis les arrêts
confirmés, vérifier comment composer les deux départs arrêtés
avec le prochain calendrier et les mêmes crédits. Le travail sur
les états de collision inévitable motive la validation de l'issue
de freinage, OMPL la distinction entre état et trajectoire,
et Hönig et al. le règlement des dépendances entre exécutions.
[Fraichard et Asama](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[OMPL](https://ompl.kavrakilab.org/stateValidation.html) ·
[Hönig et al.](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Deux agents Ground et Volume en mouvement freinent sous
   séparation continue et confirment leur arrêt sur la même horloge.
2. Un reçu retardé conserve les protections et les baux. Un refus
   de couverture ou de quota précède tout effet du freinage conjoint.
3. Le conducteur reconstruit la suite depuis les deux arrêts
   confirmés et vérifie les destinations sous les crédits restants.
4. Mesurer les budgets et la résidence du repli. Rejouer le freinage
   local, le transfert simultané et la reprise sérialisée T43.

### Prochaine action

Auditer les gardes régionales de `ForceGroup::stopEarly` et
les états d'arrêt observés. Identifier les vérifications à
réutiliser pour deux corps qui empruntent chacun une fenêtre.
