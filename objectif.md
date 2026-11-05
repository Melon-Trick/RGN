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

### P01 — Un intégrateur Studio, avec contacts observés par phase

`PreviewScene` choisit aujourd'hui un seul provider. `SceneJourney` résout
les modèles pour le domaine choisi et crée un `SceneWorld` qui interdit
les états sans support dès qu'il possède des plateformes. `ForceHost`
interdit les cibles aériennes en mode support et exige une capacité de
maintien en mode vol. Il intègre cependant déjà la même force et la même
gravité pour les deux régimes. La première unité D82 ouvre explicitement
les contacts mixtes dans ces deux propriétaires, avant le raccord Journey.

Le monde mixte vérifie les supports déclarés aux extrémités contre la
géométrie, conserve la preuve continue des phases supportées et borne le
balayage physique au-dessus du plan de référence avec une tolérance hôte
explicite. La preuve réutilise la subdivision bornée de l'enveloppe et les
budgets du monde. Elle est volontairement conservatrice pour les mouvements
sous le plan commun, même entre plateformes. Les observations du même corps
continuent d'être dérivées de l'intégration, du contact et du reçu de la même
autorité. Une phase aérienne qui peut rester en vol se freine sous gravité.
Une phase engagée vers un support finit sa réception si elle est encore en
l'air. Sur support, le freinage doit rester couvert par la géométrie. Une
continuation mixte refuse un programme de révision périmée. Le contrôle
de groupe mixte est réservé à une qualification distincte.

Plusieurs intégrateurs derrière le même propriétaire du corps dupliqueraient
les transitions, l'intégration et les contrôles de budget. Deux parcours
séparés imposeraient une nouvelle admission et un transfert de l'autorité.
Le régime par phase reste explicite via les contacts du programme, avec
la géométrie observée pour le freinage et la réception. LaValle distingue
modes et états continus. MuJoCo motive la distinction entre contact détecté
et effort de contrainte. Box2D publie les observations de contact après
intégration. OMPL distingue validité d'un état et balayage d'un mouvement.
Voir les quatre sources ci-dessus.

### Prochaine action

[D82](docs/studio.md#mixed-force-host) qualifie l'hôte sur la séquence
déclarée, avec trois catégories mixtes, onze régressions par OS et cinq
cas instrumentés. Relier `PreviewScene` aux deux providers depuis la même
géométrie et `SceneJourney` à `JoinedMovementSource`, avec propriété
explicite de la vue, des liens et des snapshots. Qualifier la recherche
de bout en bout, la publication et l'entrée Studio habituelle.
