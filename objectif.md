# Objectif RGN

## Tâche courante — Robot et autorité de navigation

U25 et U33. La [mission C++](docs/architecture.md#mission-actions)
produit des ordres corrélés, attend leurs reçus et publie leurs résultats.
Cette tranche fait piloter à un Robot une vraie session de navigation
avec un profil choisi. Le [backlog](remaining.md) suit ensuite la
projection Java et la mission qualifiée dans les deux langages.

### Contrat et choix à vérifier

- Le builder `Robot` fixe l'identité de vie, le corps, la mission,
  le profil, les services hôte et les limites. Il rattache les
  identités d'action de navigation aux capacités déclarées. L'hôte
  résout les entrées typées en observations et destinations canoniques.
  Le profil utilise les mêmes résolveurs que les demandes d'agent
  existantes. Les actions hôte génériques gardent le contrat d'ordre
  et de reçu qualifié.
- Ouvrir la navigation via `AgentPlanRequest` ou le builder
  commun qui le possède. Une tentative de mouvement retient une
  `NavigationSession`. L'ouverture suit les capacités déjà demandées
  par ce contrat, dont la stratégie de réparation dans le profil.
  Le Robot compose la planification et
  l'admission, puis laisse la propriété du mouvement à l'unique
  `MovementExecution` détenu par la session. Les phases, la géométrie,
  les permissions, le suivi et les contraintes du corps restent dans
  leurs propriétaires existants. Une deuxième exécution locale du
  Robot multiplierait les réservations et les décisions physiques.
- Publier l'ordre physique par l'interface d'hôte déjà employée par
  l'exécution, avec observation et reçu corrélés. Une arrivée confirmée
  produit le résultat de l'action. Une demande d'arrêt conserve
  la session jusqu'au reçu qui établit l'arrêt et la libération.
  Conserver les tentatives et commandes observables lorsqu'un appel
  manque de crédits. Les budgets de planification et d'exécution
  gardent le cycle de vie explicite exigé par la session. La mission
  utilise son propre crédit et un même ordre logique par appel.
- Vérifier que le propriétaire ne peut pas être remplacé par une
  autre action lorsque son mouvement ou son reçu reste non résolu.
  La reprise explicite crée une nouvelle tentative à partir des
  observations courantes, via les contrats de navigation existants.
  Le nouvel ordre utilise toujours le profil choisi et la révision
  de monde courante pour son admission.

Le séquencement des tâches, l'autorité du contrôleur et les reçus
d'action ont des rôles séparés dans les références. Le Robot de RGN
les compose avec les contrats natifs déjà qualifiés.
[Nav2, composition de planification et suivi](https://docs.nav2.org/rolling/getting_started/nav2_behavior_trees/) ·
[ROS 2, résultats et annulation corrélés](https://design.ros2.org/articles/actions.html) ·
[WPILib, commandes et propriété des ressources](https://docs.wpilib.org/en/stable/docs/software/commandbased/command-scheduler.html).

Le builder capture le contexte de navigation, le profil et les identités
d'action déclarées. Une action de navigation renvoie une valeur unitaire
à la mission et réserve la ressource de déplacement commune du corps.
Le builder vérifie ces contrats dans les définitions, y compris les
sous-machines. L'hôte résout l'ordre en entrée canonique et fournit des
observations fraîches au protocole de mouvement. Il applique les ordres
du `MovementExecution` avec son transport existant. Les autres ordres
d'action continuent de passer par le protocole générique.

Le Robot retient une tentative et ses budgets cumulatifs. Il avance le
planning par appels bornés et choisit l'admission ou le suivi configuré
avec les ports fournis. Une commande physique encore en attente reste
inspectable. Un reçu logique préparé peut attendre un crédit sans
réémettre la commande physique. La seule origine des reçus d'action
de navigation est le propriétaire qui interprète les preuves de la
session. L'hôte donne à chaque Robot une identité de vie unique pour
la mission. Il fournit l'identité physique dans la résolution, avec
une identité différente lors d'un départ sur preuve d'arrêt. Le Robot
fournit la révision croissante de chaque tentative.

L'hôte fournit les permissions de suivi après la préparation du guide.
Le Robot emprunte ces ports pendant l'admission synchrone et utilise
la révision effective du guide. La première résolution possède les
vues de monde et les révisions pour ouvrir la session. Une reprise
peut transmettre une preuve d'arrêt et un raccord explicite à
`AgentPlanRequest::afterStop`.

### Validation et prochaine action

Tracer le chemin natif du builder d'agent à l'exécution et rapprocher
ses preuves d'admission, d'arrivée et d'arrêt des reçus de mission.
Exercer cinq catégories ciblées avec un hôte générique déterministe.
Couvrir le choix du profil et des actions, l'admission et l'arrivée
confirmée, l'arrêt et les reçus obsolètes, les limites et reprises,
puis l'isolation entre deux Robots. Rejouer les seules régressions
directes des missions et des propriétaires de navigation modifiés.
