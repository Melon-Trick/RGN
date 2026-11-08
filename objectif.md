# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T145 — Enchaînement local de steering depuis Java

### Contexte et exigences

U19, U22 et U25 demandent la composition de mouvements hôte et des
opérateurs dans le DSL, avec le même contrôle depuis C++ et Java.
Le noyau sait déjà enchaîner deux phases locales sous le même
propriétaire avec un [permis de frontière](docs/kernel.md#local-steering-continuation).
Le binding local actuel ouvre une phase et reçoit ses effets jusqu'à
la libération. T144 fournit la sélection conditionnelle d'une phase.
Il reste à rendre l'enchaînement natif utilisable et observable
depuis le binding, y compris après une sélection.

### Décisions à éprouver

Raccorder le permis de frontière et la continuation au transport
existant. Le permis lie le candidat et le repli physique validé par
l'hôte. La continuation relit l'observation confirmée et le monde
courant, puis prépare sous le budget restant. Une commande en attente
garde son identité jusqu'au règlement du reçu. Le rapport Java doit
exposer la frontière, la transition et l'interruption sans créer une
deuxième autorité ni simuler des effets.

Comparer une séquence de demandes isolées à une continuation sous le
permis existant. L'ouverture répétée convient à des actions séparées
qui libèrent le corps. Elle introduirait une fenêtre de réacquisition
entre deux phases d'un même mouvement. Un séquenceur Java avec son
propre budget ou sa propre interprétation des reçus dupliquerait le
propriétaire natif. Le permis et le repli borné restent à la charge
de l'hôte. L'enchaînement conditionnel ne remplace pas un arbitre
global ni une garantie de naturalité.

[ROS 2 Actions, progression et fin observables](https://design.ros2.org/articles/actions.html) ·
[Colledanchise et Ögren, composition réactive](https://arxiv.org/abs/1709.00084) ·
[LaValle, trajectoires sous contraintes de mouvement](https://lavalle.pl/planning/ch14.pdf).

### Validation et prochaine action

Auditer la commande et le reçu C ABI, la durée de vie des callbacks
de frontière et le raccord FFM. Documenter le choix d'extension avant
de l'implémenter. Les commandes et reçus ABI 3 portent déjà les
révisions régionales, tandis que le chemin coordonné passe sa preuve
séparément. Ajouter une révision de frontière hors des structures
ABI 3, distincte des preuves régionales et de coordination. L'entrée
de proposition qui ne peut pas retourner cette révision refuse avant
émission pour une phase à frontière. Le reçu appliqué transmet la
révision observée et le noyau vérifie l'écho. Les reçus inconnus
conservent le protocole existant.
Le monde de phase retire ses callbacks après préparation. Déterminer
comment emprunter ceux de la prochaine phase pendant le seul appel
de continuation, puis exercer une continuation Ground et une en
Volume, le reçu inconnu sans rejeu, le refus sous quota et le
freinage sous la même autorité. Comparer les observations C++ et Java
avant tout adaptateur de plateforme.

L'[ouverture avec frontière locale](docs/build.md#java-local-steering-boundary)
fait valider le repli à l'hôte, puis transporte la révision de
frontière dans les commandes et reçus. Le C et Java observent la
rétention, l'attente après reçu inconnu ou incorrect et la
libération au reçu d'arrêt.

Pour la deuxième phase, conserver la configuration native effective
et le budget de l'exécution. Déterminer comment refuser une
continuation tant qu'un effet est en attente, avant toute conversion
ou appel de l'hôte. Emprunter les callbacks de la prochaine phase
uniquement pendant sa préparation. Réutiliser la continuation native
pour publier la transition sous le même propriétaire.

La frontière native expose l'observation confirmée uniquement quand
l'autorité peut préparer une suite. Le transport demande sa version
et le repère attendu, puis utilise cette observation pour le choix et
la préparation. Ce raccord évite un deuxième état de mouvement dans
le binding et une copie de la configuration hôte à chaque phase.
Le nouvel appel reçoit le modèle, la durée et l'intention, avec un
permis suivant facultatif. La configuration et les quotas d'ouverture
restent détenus dans le monde de steering. Un refus avant publication
ne produit ni reçu, ni effet. Le repli appartient toujours à l'hôte.
