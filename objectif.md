# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18f : transport de repère entre Ground et Volume

### Contexte et exigences

U18–U21 demandent des représentations composables et des repères déclarés.
[D79](docs/kernel.md#ground-volume-transitions) qualifie les liens mixtes sous
translation. [D80](docs/kernel.md#planar-physical-navigation) qualifie le
trajet 2D à corps fixe. Ground connaît déjà un repère cardinal pour sa
rasterisation. Volume conserve ses coordonnées locales. Le raccord des deux
sources doit pouvoir transporter les positions et vitesses depuis des axes
différents vers le monde physique commun.

### Travail et critères de fin

1. Auditer les conversions de points, vecteurs et enveloppes dans Ground,
   Volume et la composition. Identifier ce que les modèles et les états
   hôtes opaques doivent déclarer dans le monde commun. Comparer des axes
   cardinaux exacts, une rotation rigide générale et la conversion en amont
   par l'hôte. Décrire l'orientation, la précision, les erreurs, les coûts
   et les limites de la représentation retenue avant d'implémenter.
2. Rejouer un trajet natif support → volume → support avec axes réellement
   différents et origines décalées. Vérifier la transformation des positions
   et des vitesses non nulles, l'identité du corps, les contacts, la validation
   des obstacles dans le monde et l'arrivée observée sous la même autorité.
3. Conserver le cas translation et le parcours 2D. Vérifier les entrées de
   repère non valides, les pertes numériques ou capacités non couvertes et la
   stabilité des IDs et révisions. Les liens restent explicites.
4. Qualifier trois à cinq catégories et les régressions directes sous Windows,
   Linux et ASan/UBSan. Si la surface publique change, vérifier le consommateur
   du SDK existant. Documenter les capacités effectivement prouvées.

### Sources à confronter

[LaValle §3.2, transformations rigides](https://lavalle.pl/planning/ch3.pdf),
[Eigen, transformation d'un point et d'un vecteur](https://libeigen.gitlab.io/eigen/docs-nightly/group__TutorialGeometry.html),
[REP 103, axes et repères directs](https://github.com/ros-infrastructure/rep/blob/master/rep-0103.rst),
[Drake, représentation d'une transformation rigide](https://drake.mit.edu/doxygen_cxx/classdrake_1_1math_1_1_rigid_transform.html).

### Prochaine action

Relever les chemins qui transportent déjà un repère et les hypothèses du
modèle physique commun. Décider quelle représentation permet un raccord
réversible à la précision requise, avec un seul propriétaire des conversions.
