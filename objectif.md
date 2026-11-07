# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T46 — Reprendre quand une région redevient disponible

### Contexte et exigences

Le [banc de portée](docs/kernel.md#regional-route-scale) traverse
128 fenêtres Ground ou Volume sous quotas. Le
[banc de couverture perdue](docs/kernel.md#regional-mixed-coverage)
confirme un préfixe puis s'arrête lorsque le détail du successeur
manque. [T45](docs/studio.md#studio-regional-joint-brake) confirme
deux arrêts avant un détour sur des ports déjà disponibles.
U07 et U08 demandent de distinguer l'information manquante
d'une route impossible et de borner la résidence durant l'attente.

### P01 — Reprendre sur une disponibilité explicitement révisée

Exercer la perte du détail d'une région en aval puis son retour
sur une nouvelle révision publiée par l'hôte. Garder la destination,
le préfixe confirmé et les crédits restants. Attendre une preuve de
disponibilité avant une nouvelle recherche depuis l'arrêt observé.
Vérifier à nouveau la couverture, les ancrages et l'admission du
mouvement avant le départ. La première tranche couvre un corps
Ground ou Volume, arrêté sous couverture physique confirmée.

Comparer la recherche complète et la réparation de la partie
abstraite selon les révisions que le fournisseur peut établir.
Un essai à chaque tick consommerait du travail sur la même
information. L'ancien guide correspond à un ancien monde et
ne constitue pas une preuve de départ. LaValle motive la
reprise depuis l'état observable, Detour la disponibilité
explicite des tuiles et D* Lite la réutilisation conditionnée
par des changements de graphe identifiables.
[LaValle](https://lavalle.pl/planning/ch7.pdf) ·
[Detour](https://recastnav.com/classdtNavMesh.html) ·
[Koenig et Likhachev](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf)

### Critères de fin

1. En Ground et en Volume, régler un préfixe, exposer `missingData`
   sur le successeur et confirmer l'arrêt et la restitution des fenêtres.
2. Attendre la nouvelle disponibilité sans reconstruire la même
   requête. Distinguer les révisions répétées ou périmées et les
   refus de couverture ou de quota.
3. Repartir de l'état confirmé sous les crédits restants et
   confirmer la destination initiale avec la nouvelle révision.
4. Mesurer séparément les crédits et la résidence de l'attente et
   de la reprise. Rejouer les contrats régionaux directement concernés.

### Prochaine action

Auditer les propriétaires du chargement, de la révision et de la
reprise dans la trajectoire régionale. Repérer le point d'entrée
commun à Ground et Volume qui peut attendre puis relancer sans
dupliquer la session ou le fournisseur.
