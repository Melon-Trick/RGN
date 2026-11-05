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

### P01 — Rotation cardinale commune et précision vérifiable

Ground applique déjà des permutations signées pour ses six verticales, puis
publie les états physiques fournis par l'hôte. Volume énumère ses états dans
ses axes locaux. La composition convertit états et demandes une seule fois
à sa frontière, avant la préparation. Elle applique `R p + t` aux positions et
`R v` aux vitesses. Les modèles reçoivent le repère monde et la gravité monde.
Les identités de support et d'état opaque doivent être communes par contrat.
Le monde hôte valide le corps et les obstacles dans ce repère. Le raccord ne
transporte donc pas d'enveloppe produite en aval ni de données hôtes opaques.

Une valeur géométrique commune représente les 24 rotations cardinales directes
par trois axes signés. Ground réutilise cette rotation pour les six cas
existants. La composition ajoute une rotation explicite à chaque vue et garde
l'identité pour les appels avec translation seule. Des axes invalides, répétés
ou indirects sont refusés lors de la construction de la valeur. La permutation
est exacte pour les composantes finies. La translation reste en double et
refuse les résultats non finis. Une limite explicite et facultative permet
aussi de borner l'erreur par composante du retour point monde → point local.
Cette mesure détecte la perte de résolution locale sans prétendre borner
la préparation ultérieure ni la précision absolue du monde.

Les conversions coûtent O(1) en temps et scratch par état, sans allocation
ni matrice par nœud. Les IDs et les quotas existants restent utilisés.
Une rotation générale couvrirait des angles arbitraires, avec des termes
arrondis, un contrat de validation orthonormale et une politique pour les
enveloppes tournées. La reporter laisse ces angles à la conversion explicite
de l'hôte. Exiger cette conversion pour les repères cardinaux multiplierait
les adaptateurs et les risques de confusion entre points et vecteurs.
Les transformations rigides suivent LaValle §3.2 et Drake. La distinction
entre l'image d'un point et celle d'un vecteur suit Eigen. Les axes directs
suivent le REP 103, sans imposer ses conventions d'axes à l'hôte.

### Mise en œuvre et validation

Construire le repère commun et éprouver les 24 rotations. Rejouer un trajet
mixte avec axes et origines différents, dont un refus physique dû à un
obstacle monde. Vérifier la perte de résolution, les révisions et les
consommateurs des deux SDK existants. Rejouer les cas de translation et 2D.

Les seize cas ciblés passent sur Windows et Linux. Les cinq contrôles
instrumentés, les deux consommateurs installés, le format et le nommage
passent également. Les preuves et limites sont documentées dans
[D81](docs/kernel.md#mixed-frame-movement). Après le commit, qualifier
l'hôte Studio pour le trajet Ground–Volume sous la même autorité.
