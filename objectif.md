# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T87 — Coordonner des phases aux bornes décalées

### Contexte et exigences

U02, U18, U19 et U21 demandent la coordination de mouvements déclarés
par l'hôte, avec leurs durées physiques et leurs conditions de contact.
Le [départ T86](docs/studio.md#studio-joint-mixed-itineraries) réunit les
guides mixtes lorsque leurs phases coïncident. La transaction physique
Studio utilise encore un seul intervalle local par lot, et ses jonctions
supposent que les membres changent de phase ensemble. Un guide peut
atteindre sa prochaine phase pendant que l'autre corps est encore en vol.

### P01 — Un intervalle monde, des phases locales

Employer la prochaine borne de phase et le pas physique configuré pour
déterminer l'intervalle commun. Chaque autorité conserve la phase, le
modèle et les offsets locaux qui correspondent à cet intervalle. Au
changement de phase, la vérification inclut les trajectoires déjà
engagées des membres qui continuent. Préparer le changement de phase
et ses protections avant publication. Un reçu attendu fige l'intervalle
suivant pour l'ensemble du groupe.

Préserver les commandes locales et faire évoluer l'admission de groupe
existante. Découper et recréer les mouvements à chaque borne risquerait
de changer leur profil dynamique et leurs contacts. Une intégration
par corps suivie d'une comparaison des poses perdrait l'atomicité et
la séparation en cours de pas. Le banc doit pouvoir suivre une borne
d'un seul corps au milieu d'une phase de l'autre.

### P02 — Vérifier les guides sur leurs intervalles communs

Fusionner les bornes des guides ordonnés. À chaque intervalle, demander
les traces de la phase active dans son propre repère temporel et inclure
les maintiens nécessaires, jusqu'au reçu du dernier corps. Utiliser les
mêmes instants dans la preuve du calendrier et dans l'admission réelle.
Conserver les budgets existants, le repli séquentiel et la détection
explicite des couvertures manquantes. Un départ groupé reste le créneau
terminal des guides mobiles. L'ajout de décalages libres de départ
appartiendrait à un calendrier plus général.

Hönig et al. relient échéances et cinématique. Andreychuk et al.
définissent la séparation de mouvements aux durées indépendantes.
Phillips et Likhachev motivent la vérification d'une attente sur tout
son intervalle. Ces travaux éclairent le contrôle temporel. Les preuves
physiques continuent de relever des modèles et des requêtes de RGN.
[Hönig et al., calendrier cinématique](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf) ·
[Andreychuk et al., conflits en temps continu](https://www.ijcai.org/proceedings/2019/0006.pdf) ·
[Phillips et Likhachev, intervalles sûrs](https://www.cs.cmu.edu/~maxim/files/sipp_icra11.pdf)

### P03 — Admission physique d'une jonction décalée

La transaction nominale partage ses copies temporaires, sa validation
et sa publication. À une jonction, chaque corps qui continue présente
son dernier ordre appliqué comme témoin. Le reçu doit correspondre à
son observation courante et au temps local conservé. Ce témoin
n'applique aucun nouvel ordre. Les autres corps préparent leur
transition sous la même autorité. La séparation utilise les traces
physiques de tous les corps jusqu'à la prochaine borne.

Un pas de durée commune doit être représentable dans chaque phase
locale. La transaction refuse une différence de durée au lieu de
recaler une trajectoire. Les guides doivent garder leur autorité
jusqu'à la libération commune. Le raccord au calendrier préparera
donc le maintien des corps qui arrivent plus tôt. Les preuves de
P02 motivent le contrôle de l'intervalle continu. La réutilisation
des reçus existants évite un second propriétaire des phases.

### P04 — Fenêtres de vérification et maintiens terminaux

Le plus long guide fixe la fin du créneau. Préparer les maintiens avec
le modèle hôte autorisé, sur l'état terminal du guide court. Conserver
les durées et les jonctions du préfixe et remplacer ce préfixe à
l'admission. Une hypothèse d'occupation statique après la dernière
commande laisserait le corps sans autorité ni preuve de maintien.

Un curseur par corps balaie les bornes, et les vues bornent la conversion
des temps locaux. Le rejeu choisit un pas représentable qui reste sous
le pas configuré et sous la prochaine borne. Un reçu différé à une
transition bloque le pas suivant sans recompter la phase terminée.
Conserver l'exécution existante pour les grilles identiques. Les sources
de P02 justifient le contrôle d'intervalle, les attentes et la séparation
des mouvements de durées différentes.

### Critères de fin

1. Deux guides mixtes dont les bornes diffèrent traversent ensemble.
   L'un change de phase pendant que l'autre poursuit son mouvement.
2. Un corps qui termine avant l'autre maintient un état validé,
   avec des reçus et une horloge partagée jusqu'au règlement.
3. Un conflit interne à l'intervalle rejette la proposition commune.
   Le calendrier choisit le repli seulement s'il peut le vérifier.
4. Un refus de transaction ou un reçu différé à une jonction
   conserve l'atomicité. Rejouer les catégories T85 et T86.

### Validation et prochaine action

Les 74 CTests ciblés passent sur chaque plateforme Windows et Linux x64.
Les cinq catégories de qualification et deux régressions passent sous
ASan et UBSan Linux. Les corps terminent en un créneau quand les
fenêtres sont compatibles. Un maintien qui obstrue l'autre guide
impose le passage séquentiel dans l'ordre admissible.
[Périmètre qualifié](docs/studio.md#studio-staggered-mixed-calendar)

Archiver T87 et ouvrir l'enveloppe mesurée de la première tranche.
