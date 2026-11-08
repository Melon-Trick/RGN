# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T164 — Suivi de voie et de couloir en C et Java

### Contexte et exigences

[T25d](docs/kernel.md#steering-guide-sections) qualifie LANE_FOLLOW,
LANE_CENTER et CORRIDOR_FOLLOW. U02, U06 et U25 demandent de composer
ces préférences depuis les bindings. T163 expose déjà le guide
latéral et la correction normale.

### Décisions à éprouver

Exposer les trois résolveurs natifs sur les sections déclarées par
l'hôte. Transporter le repère et la révision, le point observé et
l'anticipation, puis restituer la cible instantanée et la correction
normale éventuelle dans les types de steering existants. Conserver
les coûts constants du transport. Le choix de section, le passage
par le recouvrement et la preuve du corps et de son repli restent
aux propriétaires existants.

Une liste de points perdrait la limite de la section. Un contrôleur
de véhicule imposerait sa propre cinématique. Un corridor de
polygones aurait besoin d'une topologie et d'un autre contrat.
Les boîtes de l'hôte qualifient uniquement les sections qu'il peut
couvrir ainsi. La cible reste liée à l'instant de la phase.
[Coulter](https://publications.ri.cmu.edu/storage/publications/pub_files/pub3/coulter_r_craig_1992_1/coulter_r_craig_1992_1.pdf) ·
[Thrun et al.](https://robots.stanford.edu/papers/thrun.stanley05.pdf) ·
[Detour](https://recastnav.com/classdtPathCorridor.html).

### Validation et prochaine action

Comparer la progression bornée, le décalage préservé et le
recentrage, puis tester la visée d'un couloir jusqu'au recouvrement.
Vérifier les refus hors section, les révisions et instants périmés,
les quotas et la durée de vie des valeurs retournées. Composer
une préférence retournée dans une phase et vérifier que le
validateur contrôle le corps. Rejouer les contrats natifs, C et
Java ciblés et le paquet installé sous Windows et Linux x64.
