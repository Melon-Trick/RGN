# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T69 — Exposer la réparation incrémentale Ground en C

### Contexte et exigences

U05, U18 et U21 demandent des stratégies remplaçables et une
composition commune. Le [contrat incrémental natif](docs/kernel.md#incremental-family)
conserve des identités stables, des changements immuables et des
grants explicites. Le [binding Ground](docs/build.md#java-ground-execution)
sait préparer et exécuter un plan statique. Il reste à porter le
contrat d'une session Ground révisable vers la frontière C, en
préparant sa génération Java et son raccord Volume.

### P01 — Auditer la session et ses dépendances

Partir de NavigationSession et de son builder existant. Identifier
les données de graphe et d'état canonique qui doivent passer la
frontière, les changements acceptés et les quotas. Distinguer la
révision de planification de l'observation du corps et de l'autorité
d'exécution. La réparation doit réutiliser la session sous le grant
explicite, avec une issue identifiable si une topologie a perdu sa
correspondance. LPA* fournit le premier scénario de qualification.

Un nouvel algorithme dans le transport dupliquerait la recherche et
ses règles de ressources. Refaire silencieusement une recherche
statique à chaque changement effacerait les garanties du contrat
révisable. Vérifier l'ownership et les durées de vie de la future
génération FFM avant de fixer les records publics.
[Koenig, Likhachev et Furcy, LPA*](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) ·
[LaValle, planification avec retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Oracle, arènes confinées](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

### Critères de fin

1. Construire et avancer une session Ground dans le même noyau
   depuis C, sous des quotas explicites.
2. Réparer après blocage et réouverture sur une source canonique
   stable, en vérifiant les ancres et les phases exactes.
3. Refuser le changement périmé ou sans correspondance et vérifier
   le statut et la propriété lors d'un refus de quota ou de callback.
4. Vérifier l'interaction entre réparation et autorité observée.
   Rejouer les contrats C ciblés sur Windows et Linux x64.

### Prochaine action

Lire les contrats C++ de construction, changements et admission.
Repérer les points réutilisables du transport Ground et inventorier
les nouvelles données et durées de vie nécessaires avant de coder.
