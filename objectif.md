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
décrit leurs garanties.

Prendre la référence sur les parcours sol et volume existants, sans
préférence, avec un build optimisé. Exposer ensuite les modes intégrés et
l'objectif personnalisé dans Java, et les modes intégrés dans Studio.
Réutiliser le noyau pour le score et le contrôle physique. Studio fournit
la mesure hôte du dégagement et rend visible un refus ou une donnée
manquante.

Qualifier cinq catégories ciblées. Vérifier le choix et la provenance du
mode, la durée de vie et les erreurs du callback Java, le refus de lissage
en cas de dégradation du score, les vrais parcours Studio et le coût à
échelle croissante. Suivre le [protocole de mesure](cahier_des_charges.md#5-ressources-mesures-et-critères-dacceptation).
Comparer les parcours existants avec la préférence désactivée et mesurer
le coût ajouté en l'activant. Isoler les appels et allocations JNI et le
temps de frame. Profiler avec FlameGraph les postes dominants et confirmer
les gains hors instrumentation.
