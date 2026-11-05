# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18e : navigation physique dans un plan 2D

### Contexte et exigences

U18–U21 demandent les mêmes services dans des mondes 2D, 2,5D et 3D.
[D79](docs/kernel.md#ground-volume-transitions) qualifie le passage explicite
entre support et espace libre avec les sources natives. Il reste à démontrer
qu'un hôte strictement plan peut préparer, rechercher et exécuter un trajet
physique par le même pipeline, avec un corps et des limites déclarés.

### Travail et critères de fin

1. Auditer les données nécessaires à un hôte 2D. Comparer une surface plane
   représentée par Ground, une source planaire spécialisée et une tranche
   de Volume. Documenter les contraintes d'état, les collisions du corps,
   la mémoire, les limites de génération et la représentation retenue.
2. Faire chercher et exécuter un détour autour d'un obstacle 2D avec le
   builder commun. Le corps, la pose et la vitesse doivent rester dans le
   plan selon le contrat choisi. Intégrer les commandes indépendamment du
   modèle et vérifier le support observé, le corps et l'autorité.
3. Vérifier que les dimensions du corps ou ses limites cinématiques changent
   le résultat. Inclure un chemin interdit hors plan, un repère décalé et des
   refus de ressources distincts d'une absence de chemin.
4. Qualifier trois à cinq catégories et les régressions directes sous
   Windows/Linux et ASan/UBSan. Documenter la couverture et les limites,
   sans nouveau moteur ni dépendance de production.

### Sources à confronter

[LaValle §4.2.1 et §4.3, configurations planes et obstacles](https://lavalle.pl/planning/ch4.pdf),
[Box2D, géométrie et shape cast](https://box2d.org/documentation/md_collision.html),
[OMPL, espace de configuration SE(2)](https://ompl.kavrakilab.org/classompl_1_1base_1_1SE2StateSpace.html).
Comparer les hypothèses de position, orientation, contact et balayage avant
un choix d'architecture. Le premier corpus peut isoler une orientation fixe,
avec une justification et une limite explicites.

### P01 — Utiliser le provider Ground dans un repère physique plan

La surface Recast décrit l'aire 2D utile dans le plan local XZ. Le sampler
construit ses états dans le plan physique déclaré, à une cote normale unique,
et l'hôte vérifie les ancres en entrée, les supports et les composantes
normales des vitesses. Ground échantillonne des centres et bords en 2,5D,
mais son adaptateur hôte fixe ici la dimension du monde à deux. Il n'y a
pas de projection silencieuse d'une demande tridimensionnelle.

Un monde test compare deux empreintes rectangulaires à orientation fixe sur
la même topologie, avec une marge de génération inférieure aux deux corps. Les
propositions suivent un cubique sans vitesse aux extrémités et sans impulsion,
dont le lieu est le segment droit. Le validateur teste la cote normale sur
toute la trajectoire, puis le segment contre chaque obstacle dilaté par les
demi-dimensions du corps. Avec B obstacles rectangulaires, le contrôle coûte
O(B) en temps et O(1) en scratch hors requête de bornes. Un second modèle à
extrémités valides produit une excursion normale que le validateur doit
refuser. LaValle §4.2.1 et OMPL SE(2) séparent deux degrés de translation
et l'orientation. La tranche fixe cette dernière explicitement. La lecture
de Box2D confirme la distinction entre balayage à orientation fixe et
rotation. Ici, le segment fermé teste aussi le contact initial.

Une source dédiée pourrait exploiter une carte 2D native sans rasteriser le
sol et réduire le coût des très grandes cartes. Cette qualification mesure
le besoin avec les contrats communs avant d'ajouter une représentation. Une
tranche de Volume imposerait des ancres sans support et des centres cellulaires
3D à filtrer. Ground garde O(N+C) états et options pour N états et C choix
aplaties, avec jusqu'à O(N*C) travail par expansion, hors validation. Il
n'offre pas de complétude continue ni de passage garanti sous la résolution
de la triangulation et de l'échantillonnage. Aucun nouveau solveur ou contrat
public n'est requis pour le premier hôte plan à corps fixe.

### Prochaine action

Les cinq cas et huit régressions passent sur Windows et Linux. Les cinq cas
passent aussi sous ASan/UBSan. Le premier réglage de génération a déclenché
la limite d'états. Le corpus final emploie un espacement de deux mètres et
512 états, et le test de refus exerce séparément la limite de deux états.
Le résultat et ses limites sont documentés dans
[D80](docs/kernel.md#planar-physical-navigation). Après le commit, reprendre
le transport explicite des repères du parcours Ground–Volume.
