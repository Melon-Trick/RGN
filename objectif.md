# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18a : corps composés dans la recherche de mouvements

### Contexte et exigences

U18, U19 et U21 demandent un corps, un repère et des contraintes
physiques explicites. La recherche de mouvements prépare chaque
transition avant de l'ajouter au graphe. Le modèle vérifie sa
dynamique et le monde reçoit l'identité du corps pour contrôler
le balayage. Les premiers essais de Studio utilisent une seule
boîte. Les essais de [steering orienté](docs/kernel.md#predicted-facing)
exercent la rotation d'un corps analytique.

Le prochain lot doit prouver qu'un même agent peut porter plusieurs
hitboxes avec des dimensions et décalages propres et que celles-ci
influencent le trajet retenu. Le contrat doit conserver l'identité
du corps, le modèle de locomotion, les profils et le coût cumulatif
des validations. La forme appartient au monde hôte.

### Travail et critères de fin

1. Auditer les contrôles de `MovementSearchSpace`, `MovementWorld`
   et les hôtes d'essai sol/volume. Comparer une enveloppe unique,
   des formes enfants portées par un corps et un volume balayé
   précompilé. Étudier l'attachement de formes au même corps
   dans [PhysX](https://nvidia-omniverse.github.io/PhysX/physx/5.4.1/docs/RigidBodyCollision.html)
   et [Box2D](https://box2d.org/documentation/md_simulation.html),
   puis les bornes de déplacement continu de S126
   [LaValle](https://lavalle.pl/planning/ch5.pdf).
2. Construire un hôte d'essai sous quotas. Les formes restent liées
   à une révision et à un repère. Une validation partielle ou
   incertaine ne peut pas produire une transition admissible.
   Démontrer un détour choisi par la recherche parce qu'une forme
   secondaire touche un obstacle, puis un cas où l'enveloppe globale
   couvre un passage libre entre les formes. Vérifier aussi un contact
   créé pendant la rotation entre deux poses libres.
3. Qualifier trois à cinq catégories ciblées, dont les dimensions,
   le balayage, les limites du modèle, les révisions et les quotas.
   Couvrir le sol et le volume avec les chemins réellement retenus
   et vérifier l'admission. Préciser les formes et hypothèses de
   l'hôte d'essai ainsi que le coût, sans recopier la géométrie dans
   les états de recherche.

### Décision P01 — Formes locales conservées par l'hôte

PhysX et Box2D associent plusieurs formes au même corps. LaValle S126
exige de couvrir les configurations intermédiaires lors du contrôle
d'une transition. On réutilise donc l'identité de corps et le contrôle
continu existants, avec une boîte locale par forme dans la fixture.
Pour des translations monotones sur un seul axe, l'enveloppe du
centre translatée et dilatée par chaque boîte couvre son balayage.
L'enveloppe fusionnée est moins précise entre les formes. Un volume
balayé précompilé imposerait des hypothèses sur les trajectoires et
une invalidation liée à la forme et à sa révision. Il n'est pas
nécessaire pour vérifier ce contrat. Les rotations nécessitent un
contrôle distinct. Sources indépendantes du critère 1 ci-dessus.

### Décision P02 — Balayage d'un demi-tour dans un monde analytique

Conserver les boîtes locales et faire tourner le corps autour de
son axe vertical à centre fixe. Les deux routes atteignent la même
pose. Un demi-tour passe devant un obstacle plan et le détour
angulaire passe derrière. La projection d'une boîte par rapport au
plan donne une borne sur tout l'intervalle et une pose cardinale
exacte témoigne du contact. Toute trajectoire que ces bornes ne
permettent pas de trancher reste sans certificat. Le modèle hôte
borne aussi vitesse et accélération angulaires pour ce mouvement.

La rotation d'un point décalé suit S125
[Baraff](https://www.cs.cmu.edu/~baraff/sigcourse/notesd1.pdf).
S126 [LaValle](https://lavalle.pl/planning/ch5.pdf) motive une preuve
sur tout le segment. S127
[Catto](https://box2d.org/documentation/md_collision.html) décrit
les limites d'un contrôle temporel approximatif avec rotation.
Les seules poses extrêmes manquent le contact du demi-tour.
Une enveloppe indépendante de l'angle est sûre pour accepter
un volume disjoint, mais trop large pour distinguer les deux routes.
Une subdivision avec bornes pourrait traiter des courbes plus
générales, au prix d'un coût dépendant de la marge. La fixture
privilégie ici un témoin exact à coût borné sans changer l'API.

### Qualification et suite

[D73](docs/kernel.md#compound-body-search) prouve le choix en
translation, avec dimensions, limites de vitesse, révisions et quotas.
[D74](docs/kernel.md#compound-body-rotation) prouve le choix en
rotation entre deux poses libres et l'admission sur les deux domaines.
Cinq catégories, trois régressions directes sur Windows/Linux et
cinq passages ASan/UBSan. Formatage et nommage contrôlés.

Ground et Volume portent déjà l'identité du corps et les variantes
d'état. Studio reste lié à une seule boîte dans la scène, la validation
et l'affichage. Qualifier ensuite les formes multiples dans ses parcours
natifs et dans son contrôle du mouvement intégré.
