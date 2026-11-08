# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T130 — Partager le voisinage des preuves par pas sur Paper

### Contexte et exigences

[T108](docs/build.md#java-external-avoidance) qualifie la vérification d'une
trace physique fournie par l'hôte. Le [banc Paper](docs/build.md#minecraft-external-avoidance)
vérifie deux traces à chaque pas, face aux mêmes acteurs indépendants. Il
construit deux fois le même voisinage natif. [T129](docs/build.md#java-shared-group-population)
permet déjà aux preuves de groupe d'emprunter la population immuable.
Pour U03, U04, U06, U07 et U19, appliquer cette propriété à la trace hôte
et la vérifier au point de publication du banc réel.

### P01 — Emprunter l'instantané dans le transport de la trace

Ajouter une entrée C et une surcharge Java qui empruntent le handle et
le comparent au monde, à la population et au repère attendus. Réutiliser
le contrôle de provenance et de ressources des preuves de groupe, avec
un seul candidat. La trace garde ses champs et son callback de bornes
existants. Réutiliser le même balayage, la comparaison de l'observation
exacte et les mêmes refus. Garder l'entrée brute pour les consommateurs
ponctuels et l'ABI existante.

Le transport de la trace et l'emprunt demandent O(1) travail et stockage
temporaire hors callback et balayage. Les A observations et l'index
restent imputés à leur propriétaire. Un index Java ou une vérification
d'extrémités dupliquerait ou affaiblirait la preuve native. Un accès
global implicite perdrait la maîtrise du thread, de la révision et
de la durée de vie.
[Karras, construction d'index spatial](https://research.nvidia.com/publication/2012-06_maximizing-parallelism-construction-bvhs-octrees-and-k-d-trees) ·
[Redon et al., vérification continue](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, durées de vie FFM](https://openjdk.org/jeps/454) ·
[Van den Berg et al., hypothèses d'évitement réciproque](https://gamma-web.iacs.umd.edu/ORCA/).

### P02 — Borner l'instantané au pas observé de Paper

Construire un handle pour les observations des deux mouvements et du
voisin indépendant du pas courant. Le fermer après les deux preuves.
Garder la comparaison des relevés avant publication et décliner les
commandes sur erreur, comme dans le pilote actuel. Compter les
constructions et les preuves exécutées. Le scénario utilise la zone
chargée, la physique et les bornes déjà qualifiées. Deux traces de la
même révision peuvent partager l'index. Les poses d'un pas précédent
pourraient rendre la preuve suivante périmée.

Étendre la validité à plusieurs ticks éviterait d'autres constructions
au prix d'hypothèses différentes sur les mouvements et les apparitions.
Le pilote de test conserve une nouvelle observation par pas et le quota
de création séparé du quota de chaque preuve. La qualification reste
celle du banc isolé.
[Paper, inventaire et chunks chargés](https://jd.papermc.io/paper/26.1.2/org/bukkit/World.html#getNearbyEntities(org.bukkit.util.BoundingBox)) ·
[Herlihy et Wing, validation et publication](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Redon et al., vérification continue](https://gamma-web.iacs.umd.edu/ARTICULATE/).

### Critères de fin

1. En C et Java, comparer les formes brute et empruntée sur le détour,
   l'interception, le freinage et la couverture insuffisante. Exercer
   l'observation, le repère, les bornes du callback et les quotas.
2. Vérifier qu'une population sert les deux traces d'une même observation
   et qu'une révision périmée refuse la publication. Vérifier la portée
   de l'emprunt et les deux autorités sans modifier leurs commandes.
3. Rejouer les contrats ciblés Windows et Linux, le paquet Windows,
   le contrat du lanceur et le banc groupé sur le serveur Paper isolé.
   Documenter le nombre de constructions et de preuves, les arrivées et
   le dégagement minimal, ainsi que le coût de la construction.

### Prochaine action

Les contrats C et Java, le paquet Windows et le lanceur passent.
Le serveur confirme 240 constructions pour 480 preuves sur les deux
plateformes avec le pilote final. Publier
[la qualification](docs/build.md#minecraft-shared-trace-population)
puis vérifier la résidence physique sur un parcours régional groupé long.
