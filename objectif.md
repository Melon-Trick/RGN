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

[LaValle §4.2.2, configuration d'un corps dans le plan](https://lavalle.pl/planning/ch4.pdf),
[Box2D, géométrie et shape cast](https://box2d.org/documentation/md_collision.html),
[OMPL, espace de configuration SE(2)](https://ompl.kavrakilab.org/classompl_1_1base_1_1SE2StateSpace.html).
Comparer les hypothèses de position, orientation, contact et balayage avant
un choix d'architecture. Le premier corpus peut isoler une orientation fixe,
avec une justification et une limite explicites.

### Prochaine action

Auditer Ground et le modèle physique pour identifier la représentation plane
la plus simple qui conserve une preuve de balayage et un graphe suffisamment
expressif. Définir le corpus et consigner le choix avant implémentation.
