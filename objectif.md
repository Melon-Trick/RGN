# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T110 — Qualifier le lissage après réparation dans les sessions C et Java

### Contexte et exigences

U04, U19–U24 demandent la composition des stratégies et la
préservation de la physique hôte. Les [plans statiques](docs/build.md#java-plan-smoothing)
sélectionnent déjà des passes natives en C et Java. La
[session native](docs/kernel.md#owner-smoothing) peut lisser une
proposition future alors qu'une autorité antérieure reste
engagée. Les sessions Ground et Volume du binding réparent
déjà leur graphe mais n'exposent pas cette préparation.

### P01 — Rattacher les permissions à l'épisode de réparation

Réutiliser la sélection ordonnée et la conversion bornée du
transport T109. L'opération de session doit vérifier la
provenance de l'épisode courant et de sa séquence, puis
déléguer au propriétaire natif qui contrôle le snapshot et
le monde actuel. Un contrôle limité aux indices réutiliserait
des permissions après un changement de graphe. Une copie
lissée hors du propriétaire séparerait le résultat de ses
révisions et de l'admission. Le lissage doit avoir son grant
propre et la commande déjà publiée doit conserver son
identité, son reçu et ses conditions de règlement.
[Koenig et Likhachev, D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf) ·
[MoveIt 2, ordre des post-traitements](https://moveit.picknik.ai/main/api/html/classplanning__pipeline_1_1PlanningPipeline.html) ·
[OpenJDK, transport jextract](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Distinguer une même révision dans deux épisodes

La préparation initiale d'une séquence reprend la révision
de requête. Une sortie lissée peut donc porter la même valeur
que la première séquence de l'épisode suivant. La session
expose ensemble l'épisode et la révision de la proposition.
Elle refuse l'ancien épisode avant de convertir les permissions,
y compris pendant que la réparation prépare le nouveau résultat.
Le propriétaire natif vérifie ensuite le graphe, le snapshot
et le monde courant. Forcer une identité de séquence globale
ajouterait un mécanisme de provenance au noyau pour une
frontière déjà représentée par son compteur d'épisodes.
Le transport partage la conversion et le quota du plan
statique. La transaction de session conserve l'exécution
indépendante de la proposition. L'ordre des passes,
l'épisode de recherche et l'emprunt des données suivent P01.

### Critères de fin

1. Les sessions Ground et Volume peuvent choisir une passe
   native ou une chaîne dès l'ouverture et lisser explicitement
   une proposition prête avec des permissions versionnées.
2. Une réparation et un nouveau départ invalident les permissions
   de l'ancien épisode. Le budget de lissage reste séparé des
   grants de réparation et d'exécution.
3. Le lissage d'une proposition future préserve une autorité
   engagée et son reçu en attente. La nouvelle proposition
   atteint une arrivée observée après règlement et admission
   explicites. Vérifier la parité C/Java et les refus concernés.
4. Rejouer les contrats directs et documenter les limites du
   raccord, notamment celles des modèles et extensions hôtes.

### Prochaine action

T110 est validée sur Windows et Linux x64. Les
[résultats](docs/build.md#java-session-smoothing) décrivent
les contrôles d'épisode, de grants et de reçus. Après le commit,
remplacer ce bloc par la prochaine tâche.
