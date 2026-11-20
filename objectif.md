# Objectif RGN

## Tâche courante — Actions de mission et arbitrage

U25 et U33. La [mission native](docs/architecture.md#mission-hierarchy)
sait composer des états, des échéances et des sous-machines à ports typés.
Cette tranche ajoute les actions qui durent plusieurs pas, leurs résultats
et l'arbitrage de leurs ressources. Le [backlog](remaining.md) suit ensuite
le raccord Robot aux autorités de navigation et la projection Java.

### Contrat et choix à valider dans le code

- Déclarer les actions par identités fortes, schémas d'entrée et de sortie
  et ressources requises. Le C++ possède le contrat et la validation.
  La mission produit un ordre d'action corrélé à son instance et à sa
  tentative. L'hôte exécute l'ordre et retourne un reçu typé. Garder la
  sélection logique séparée de la publication d'un effet. Un rappel
  direct pendant l'évaluation d'une garde rendrait un refus après rappel
  impossible à traiter comme un pas atomique.
- Distinguer émission, acceptation, exécution, arrêt demandé et fin
  confirmée. Garder la ressource jusqu'au résultat terminal du propriétaire.
  Vérifier les identités de tentative, l'état du cycle et le type des reçus
  avant de modifier les faits. Un résultat tardif ou dupliqué conserve les réservations
  de la tentative active. Une reprise explicite reçoit une
  nouvelle tentative et respecte les politiques d'action.
- Composer des séquences et des groupes parallèles derrière un propriétaire
  commun. Les séquences ouvrent le prochain enfant après succès. Le groupe
  parallèle coordonne des enfants autorisés, publie selon un ordre stable
  et attend les fins confirmées avant de clore un échec ou une annulation.
  Comparer un état compact par nœud à un exécuteur indépendant par
  branche. Réemployer la validation structurelle existante lorsque ses
  invariants correspondent. Séparer la projection d'un ordre hôte des
  calculs de composition et de concurrence.
- Réserver des ressources déclarées avant publication et borner la mémoire
  des actions actives, les entrées de reçus et le travail par appel.
  Vérifier les conflits sur les ressources de même identité et donner un
  résultat explicite quand une ressource attend sa libération. Une simple
  priorité sans reçu d'arrêt ne suffit pas à autoriser une deuxième
  action sur le même corps. L'instance garde une seule autorité d'action
  par ressource. La prochaine tranche raccorde les ordres de mouvement
  à l'autorité physique existante.

Les sources distinguent la demande d'arrêt de sa confirmation, les
réservations de sous-systèmes et la composition d'actions à longue durée.
Le noyau garde son horloge hôte et ses quotas publics.
[ROS 2, cycle de vie et annulation des actions](https://design.ros2.org/articles/actions.html) ·
[WPILib, ressources et commandes concurrentes](https://docs.wpilib.org/en/stable/docs/software/commandbased/command-scheduler.html) ·
[BehaviorTree.CPP, actions réactives et asynchrones](https://www.behaviortree.dev/docs/tutorial-basics/tutorial_04_sequence/).

Le plan natif compile un arbre préordonné partagé. Le crédit et les
invariants de structure sont ceux déjà employés par les conditions.
L'instance retient un enregistrement par nœud et un propriétaire par
ressource déclarée. Une séquence mémorise son premier sous-arbre
inachevé. Un groupe parallèle ouvre ses branches dans l'ordre déclaré
et les actions sur la même ressource attendent. L'échec d'une branche
arrête les autres branches actives du plan, puis attend leurs reçus
terminaux. Un exécuteur par branche dupliquerait ses ressources et
rendrait les conflits interbranches plus difficiles à arbitrer.

Chaque ordre transporte une portée unique fournie par l'hôte, un numéro
croissant de tentative et l'indice de l'invocation. Les reçus valident
ces trois données et le statut courant. Un ordre d'arrêt reste corrélé
à la tentative démarrée. La reprise explicite conserve les invocations
réussies et n'est permise que si les invocations interrompues sont
déclarées reprenables. Elle émet de nouveaux numéros de tentative.

`act` relie une transition à une composition d'actions et à ses ports
de sortie. Le pas réserve la composition avant de publier la transition.
Une seule composition appartient à la racine de mission, y compris
lorsque la transition vient d'une sous-machine. La racine attribue
des générations croissantes à partir de l'identité de vie fournie
par l'hôte. Le plan garde la portée propriétaire jusqu'à la fin
confirmée. L'hôte peut demander l'arrêt et continuer à traiter les
reçus lorsque la sortie logique attend.

Le reçu terminal transfère les valeurs et réserve un événement unitaire
interne. Le résultat d'action précède une fin de sous-machine qui
pourrait demander la même sortie. La sortie retire les fins du montage
quitté. Les événements de résultat appartiennent à la portée de l'action
et utilisent une place distincte de la file externe. Ces choix permettent
de traiter un résultat même quand le FIFO contient déjà un ordre de sortie.

### Validation et prochaine action

Le moteur d'actions et son raccord aux transitions sont implémentés.
Les cinq catégories et quinze régressions passent sous Windows x64.
Le scénario de référence mesure 241 octets retenus pour une action et
761 pour une mission qui la lance. Ce lancement consomme 13 crédits.
Une attente de ressource stable coûte un crédit par interrogation.
La même qualification est en cours sous Linux x64.
