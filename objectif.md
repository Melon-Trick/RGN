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

### P02 — Conserver les identités et la transaction du noyau dans le transport

Utiliser le handle C de plan pour partager l'inspection et le cycle
de vie. La session possède une source Ground stable, un snapshot
immuable et un monde courant séparé. Le transport reçoit les IDs
canoniques d'un lot complet, ou d'un sur-ensemble conservateur
borné. L'appelant reste responsable des deux extrémités des arcs
modifiés. Une source différente impose un redémarrage explicite.
Le snapshot et son grant sont retenus seulement après adoption
effective. Exposer séparément statut, décision et révisions pour
qu'un échec terminal après adoption reste observable.
Le monde courant publie sa propre révision. Le noyau vérifie la
correspondance avec le snapshot avant l'assemblage physique.

Une liste de positions ne suffit pas à identifier les états physiques
et arcs touchés. Diffuser le snapshot courant à l'ancien plan
violerait l'immuabilité et confondrait admission et réparation.
Le premier lot porte l'ouverture, l'avance, l'inspection et la
réparation. L'admission et les reçus restent à raccorder et qualifier.
[Koenig et al., arcs incidents et réparation LPA*](https://idm-lab.org/bib/abstracts/papers/aij04.pdf) ·
[LaValle, état observé](https://lavalle.pl/planning/ch8.pdf) ·
[Oracle, rétention par arène](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

### P03 — Déléguer les reçus à l'autorité détenue par la session

L'admission C d'une session reçoit un grant propre et expose le
bit d'adoption. Le grant reste possédé jusqu'au remplacement de
l'autorité, y compris si l'admission échoue après adoption.
Les appels C de proposition, reçu, prélèvement et interruption
réutilisent leur encodage et délèguent à NavigationSession. Le
rapport lit l'arrivée observée depuis l'autorité native.
La réparation conserve le grant d'exécution et le reçu en attente.

Un second contrôleur dans le transport dupliquerait la transition
d'autorité et pourrait publier un effet supplémentaire. La
destruction reste refusée tant qu'un effet attend son reçu ou
qu'une autorité est engagée.
[LaValle, retour d'état](https://lavalle.pl/planning/ch8.pdf) ·
[Birrell et Nelson, identification et résultat d'un effet](https://www.cs.cmu.edu/~15712/papers/birrell84.pdf) ·
[Oracle, durée de vie confinée](https://docs.oracle.com/en/java/javase/25/docs/api/java.base/java/lang/foreign/Arena.html)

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

Le [lot C de planification](docs/build.md#c-ground-incremental-planning)
passe sur Windows et Linux. Raccorder l'admission à budget explicite
et les commandes/reçus à l'autorité détenue par NavigationSession.
Qualifier la réparation avec reçu en attente, la poursuite de
l'interruption, et le refus de destruction tant que l'autorité
reste engagée. Réutiliser le transport d'exécution existant.
