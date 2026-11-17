# Objectif RGN

Le [backlog](remaining.md) conserve les 22 points qualifiés de la
refonte. Les exigences U26–U29 ouvrent quatre capacités supplémentaires
dans le [cahier des charges](cahier_des_charges.md).

## Tâche courante — T177 — Préférences de corridor U29

### Contexte

Un itinéraire physiquement valide peut être choisi pour sa durée ou
sa marge. Le choix doit influencer la recherche et rester applicable
après lissage. L'intégrateur sélectionne un mode intégré ou fournit le
sien depuis le DSL, dont le contrat est défini en C++.

### Décision, alternatives et limites

La sélection est une section atomique du profil et de la demande.
Trois calculs séparés sous `algorithms/` utilisent le temps préparé,
le déficit relatif de dégagement pondéré par ce temps, ou leur somme
avec un poids fourni. La cible de dégagement et le poids sont publics.
Un objectif personnalisé immuable peut remplacer un mode intégré dans
le DSL C++. Chaque coût est fini, non négatif et reproductible sous la
même révision. Le corps est validé avant l'appel. Le dégagement requis
pour noter un parcours doit couvrir le balayage et venir de l'hôte.
Recherche, réparation, lissage et steering conservent leurs registres
et acceptent leurs propres extensions. Le corridor utilise un objet
de score partagé avec le profil et le contrôle du lissage. Une interface
universelle de callback masquerait les différences entre score, état
de recherche, proposition de lissage et commande de steering.

Le noyau exact additionne les scores sur les mêmes arcs physiques et
rejoue chaque score après préparation. Le coût du modèle reste celui de
l'exécution. Une proposition lissée remplace la séquence seulement si
son objectif reste au moins aussi favorable. Les vues de réparation
appliquent le même contrat aux arcs. L'hôte déclare les changements de
coût dans ses lots. La topologie régionale conserve ses propres coûts
abstraits et le nouveau choix s'applique à son raffinement physique.
Une politique au lissage seul ne peut pas choisir un autre corridor.
Maximiser la marge minimale demanderait une autre forme de coût que
l'objectif additif de ce lot. Le dégagement est une préférence
en plus des validations physiques requises pour chaque mode.

[OMPL, longueur et marge](https://ompl.kavrakilab.org/optimalPlanning.html) ·
[Nav2, coûts et marges en recherche](https://arxiv.org/abs/2401.13078) ·
[Detour, requêtes de marge aux murs](https://recastnav.com/classdtNavMeshQuery.html).

### Validation et prochaine action

Les 13 catégories natives ciblées passent sous Windows et Linux. Elles vérifient
les deux routes, les poids, la durée de vie du score personnalisé dans
le DSL, l'absence de capacité hôte, le refus au lissage et le coût de
la réparation LPA*. Le [contrat natif](docs/navigation.md#corridor-route-objectives)
décrivent leurs garanties. Il reste à exposer les stratégies et le
diagnostic dans Studio, à projeter la sélection et le callback hors
C++, puis à qualifier ces entrées sur le même contrat.
