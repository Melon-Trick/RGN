# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T35 — Borner le coût du détail régional

### Contexte et exigences

U07 et U08 demandent de maîtriser le coût de la navigation sur une longue
distance. Le [banc T34](docs/studio.md#studio-regional-native-course) qualifie
la résidence combinée de deux corps sur deux et huit passages. Le pic reste
à 1 264 octets PMR dans les deux cas. Les crédits de construction du détail
passent de 2 148 à 18 672 pour quatre fois plus de régions chargées, à
géométrie locale identique. Le classificateur visite toutes les boîtes hôtes
pour chaque cellule. L'oracle de forces a ses propres parcours ; ses coûts
doivent être distingués avant d'attribuer la croissance à un seul composant.

### P01 — Mesurer puis réduire le parcours de géométrie distante

Garder le banc T34 comme oracle de composition. Mesurer séparément
construction des volumes, préparation des mouvements et validation hôte.
Confirmer les piles dominantes par FlameGraph borné, en séparant CPU et
crédits. Comparer des scènes à motif local fixe qui diffèrent par la
distance ou le nombre de solides éloignés. Inclure le coût de préparation
de toute structure d'accélération et ses octets retenus.

Comparer le filtrage des solides une fois par tuile (scratch borné, mais
lecture globale à chaque chargement) à un index statique partagé par
révision (coût de construction et mémoire retenue amortis). Un index
dynamique n'est pertinent que si les mises à jour observées le justifient.
Une exclusion doit être conservatrice sur les boîtes fermées, y compris
aux frontières. Aucun repli silencieux vers une recherche hors budget,
aucune copie d'index par corps, aucune modification des permis ni des
durées de vie des baux. La structure retenue et ses limites seront
documentées après la mesure, avant son intégration.
[CGAL, arbre AABB statique](https://doc.cgal.org/latest/AABB_tree/index.html) ·
[Box2D, arbre dynamique et requêtes d'enveloppes](https://box2d.org/documentation/group__tree.html) ·
[Gregg, mesure CPU avec FlameGraph](https://www.brendangregg.com/flamegraphs.html)

### Première mesure

Sous WSL Debug, `perf record` sur 24 invocations de `course-residence`
(deux et huit passages par invocation) utilise `cpu-clock:u`, 199 Hz,
DWARF 4 096 octets et `--max-size=8M -B -N`. Seul le SVG de 190 662 octets
reste dans `build/gradle/validation/regional-detail-t35/baseline.svg` ;
la capture et les piles sont temporaires. La taille de la capture était
d'environ 1 Mo. Les poids inclusifs, qui se recouvrent, donnent 34,3 %
pour les piles ForceHost, 4,3 % pour `prepareMovement`, 2,4 % pour
`PassageMap::load` et 0,5 % pour `BoxVolumeGeometry::classify`. La branche
de contrôle de trace sous `ForceHost::applyTrace` apparaît à 17,9 %.

Ce profil court mélange les deux longueurs et les démarrages. Les piles
DWARF bornées peuvent perdre leurs ancêtres. Il localise un coût à
approfondir chez l'hôte physique et ne mesure pas un gain. La croissance
des crédits du chargement reste un problème de budget ; sur ce corpus,
elle ne correspond pas au principal poste CPU. Vérifier séparément les
visites de solides dans `BoxBodyWorld` et `BoxVolumeGeometry` avant de
choisir une structure. Une optimisation du seul octree ne traiterait
pas le contrôle de trace observé.

### P02 — Partager un index de boîtes fermé dans le parcours Volume

Le banc sépare deux et huit passages, avec zéro puis 32 solides ajoutés
hors des fenêtres et des balayages. À huit passages les crédits de détail
passent de 18 672 à 72 432, et les crédits hôte de 41 906 à 109 039. Les
pics de fenêtre et de détail ne changent pas. Le filtrage par tuile
réduirait le coût de l'octree, mais le balayage physique pourrait sortir
de la tuile. Une hiérarchie AABB statique partagée sert les deux requêtes
sur les solides immuables du même parcours Volume.

Construire une fois sous quota PMR et débiter le travail du grant de
navigation avant tout effet. Partitionner les indices par médiane et
stocker un saut de sous-arbre pour parcourir sans pile ni allocation.
Les feuilles groupent au plus quatre indices. Pour un seul groupe, le
parcours direct ne requiert aucune allocation. Conserver les prédicats
exacts de chevauchement et d'inclusion, et refuser une requête incomplète.
Une scène dense peut encore nécessiter un parcours linéaire. L'index
reste propre à la composition régionale et son coût est mesuré à part.
[PBRT, hiérarchie linéarisée et partition médiane](https://pbr-book.org/4ed/Primitives_and_Intersection_Acceleration/Bounding_Volume_Hierarchies) ·
[CGAL, intersection statique par enveloppes](https://doc.cgal.org/latest/AABB_tree/index.html) ·
[Box2D, filtrage des balayages](https://box2d.org/documentation/group__tree.html)

### Critères de fin

1. Comparer les classifications à un parcours exhaustif indépendant,
   y compris les contacts de frontière et les chevauchements de solides.
2. Réduire le travail sur les scènes à géométrie locale fixe et quantifier
   construction, mémoire temporaire, résidence de l'index et coût amorti.
3. Conserver arrivées, repli, refus sous quota et protection après reçu
   inconnu dans les régressions directes T34.
4. Conserver des mesures avant/après et un profil borné, sans déduire
   de cette fixture les limites de production.

### Prochaine action

Faire varier séparément la longueur du trajet et le nombre de boîtes hors
des régions chargées. Mesurer les visites par chargement et par pas
physique, puis sélectionner la structure la plus simple qui réduit les
deux coûts démontrés sous le même budget.
