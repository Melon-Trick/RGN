# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T129 — Réutiliser l'instantané de voisinage dans les preuves de groupe

### Contexte et exigences

[T125](docs/build.md#java-shared-avoidance) partage un voisinage natif
immuable entre autorités d'exécution. [T128](docs/build.md#java-session-group-proof)
applique les mêmes preuves de départ et de freinage aux Plans et aux Sessions,
mais leurs entrées publiques redécodent les acteurs et reconstruisent l'index
à chaque tentative. U03, U04, U06, U07 et U19 demandent une coordination
générique sous quotas, avec un propriétaire par mouvement et des preuves
physiques cohérentes.

### P01 — Emprunter le même index sous sa révision

Ajouter aux deux preuves un accès explicite par l'instantané existant.
Emprunter sa population sur le thread propriétaire pour le seul appel.
Vérifier en O(1) les révisions attendues du monde physique, de la population
et du repère. Conserver la révision du monde dans le handle, avec les
révisions de population et de repère déjà détenues par son index.
Le vérificateur continue de vérifier l'heure, les observations exactes,
l'horizon, les enveloppes et la couverture. Le handle ne prolonge aucune
preuve ni autorisation. La transaction et les reçus restent chez l'hôte.

Un cache global introduirait une seconde gestion d'identité et de durée
de vie. Recréer l'index à chaque preuve évite de conserver des données,
mais répète la conversion et la construction même à révision égale.
Le choix retenu permet à l'hôte de garder ou de détruire la population
selon son usage.
[Karras, construction de hiérarchies spatiales](https://research.nvidia.com/publication/2012-06_maximizing-parallelism-construction-bvhs-octrees-and-k-d-trees) ·
[Herlihy et Wing, point de validation d'une opération](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Redon et al., séparation continue](https://gamma-web.iacs.umd.edu/ARTICULATE/) ·
[OpenJDK, génération des bindings FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Facturer la construction et chaque preuve à leurs propriétaires

Garder les points d'entrée C et Java qui acceptent une liste brute.
Les deux formes partagent les contrôles de membres et les vérificateurs
géométriques. L'instantané impute la conversion, l'index et ses octets
résidents à son quota de création. Chaque tentative impute les vues,
le balayage et les callbacks à son propre quota de travail et de mémoire
temporaire. Le transport FFM convertit uniquement les G membres, en
O(G) temps et octets temporaires, sur la forme avec handle. La forme
brute reste disponible pour les appels ponctuels. Comparer le travail
cumulé et le pic natif total, avec les octets résidents de l'instantané
comptés pendant chaque preuve qui l'emprunte.
L'instantané est partagé entre tentatives à observations égales. Le
freinage après un départ appliqué utilise la nouvelle révision observée.

Modifier les signatures existantes casserait les consommateurs C et
Java. Laisser deux vérificateurs physiques rendrait leur parité difficile
à garantir. La séparation des allocations par durée de vie réutilise
le propriétaire existant et conserve les mêmes bornes physiques.
Voir P01 pour les sources et les limites.

### Critères de fin

1. Utiliser le même handle pour plusieurs preuves de départ et de freinage
   sur un groupe mixte Plan/Session, en C et Java.
2. Vérifier la parité avec la forme brute sur réussite et refus physiques,
   y compris couverture insuffisante, ainsi que les quotas d'appel distincts
   de la construction.
3. Refuser les révisions divergentes, les observations périmées et l'accès
   hors du thread propriétaire. Vérifier en Java la fermeture et le refus
   de réemploi du handle fermé. Les refus préservent les séquences.
4. Mesurer sur la même population la construction, les tentatives répétées,
   la mémoire résidente et le pic temporaire. Inclure la construction unique
   dans le coût cumulé et indiquer le nombre de tentatives. Rejouer les
   contrats ciblés Windows et Linux ainsi que le paquet Windows.

### Prochaine action

Les formes brute et partagée passent en C et Java sur les deux plateformes.
Le paquet Windows rejoue la comparaison. Sur quatre tentatives à 66 acteurs,
les séries consomment 71 à 73 % de crédits en moins, création incluse, avec
176 octets de plus au pic total natif. Publier
[la qualification](docs/build.md#java-shared-group-population), puis
étendre le partage aux deux preuves de trace effectuées à chaque pas de Paper.
