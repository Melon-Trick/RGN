# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T18g : trajet mixte dans l'hôte physique Studio

### Contexte et exigences

U18–U21 demandent une composition de services avec des liens déclarés par
l'hôte. [D79](docs/kernel.md#ground-volume-transitions) et
[D81](docs/kernel.md#mixed-frame-movement) qualifient le parcours du noyau
entre support et espace libre. Dans Studio, `PreviewScene` sélectionne une
représentation, et `ForceHost` choisit un régime global de support ou de vol.
Le trajet mixte doit passer par les mêmes propriétaires avec un seul corps,
un monde physique cohérent et une seule autorité de mouvement.

### Travail et critères de fin

1. Auditer la production des données Ground et Volume dans `PreviewScene`,
   les durées et modèles résolus dans `Journey`, et les vérifications de
   support, de force, d'arrêt et de publication dans `ForceHost`. Comparer
   un régime physique par commande, plusieurs intégrateurs spécialisés
   derrière une seule autorité et des parcours séparés. Consigner la
   responsabilité des observations et les limites avant d'implémenter.
2. Faire rechercher et exécuter une scène mixte à partir des deux providers
   natifs et de liens hôtes déclarés. Conserver une seule observation du
   corps, une seule autorité et les budgets cumulatifs. Vérifier le départ,
   les vitesses aux jonctions, le dégagement du corps et l'arrivée sur support.
3. Exercer une jonction bloquée, une interruption physique et une révision
   ou un épuisement de ressources. Les commandes restent liées à la scène
   qui les a autorisées jusqu'à une publication ou une interruption validée.
4. Qualifier trois à cinq catégories et les régressions directes Ground et
   Volume sur Windows et Linux, avec les cas physiques sous ASan/UBSan.
   Vérifier la scène par l'entrée Studio habituelle sous Windows. Documenter
   la couverture, les réglages hôtes et les capacités qui restent ouvertes.

### Sources à confronter

[LaValle §7.3, états et transitions hybrides](https://lavalle.pl/planning/ch7.pdf),
[MuJoCo, contact et forces de contrainte](https://mujoco.readthedocs.io/en/stable/computation/index.html),
[Box2D, observations de contact après intégration](https://box2d.org/documentation/md_simulation.html),
[OMPL, validation de mouvement](https://ompl.kavrakilab.org/stateValidation.html).

### Prochaine action

Relever où le régime global interdit aujourd'hui un transfert vers ou depuis
l'espace libre. Définir la frontière entre la commande autorisée, la preuve
physique et la transition observée, puis choisir le point d'extension commun.
