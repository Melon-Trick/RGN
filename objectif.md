# Objectif RGN

## Tâche courante — Graphe de mission, événements et faits typés

U25 et U33. Les conditions et branches immuables sont disponibles dans
le noyau et retournent un choix sous crédit. Cette tranche les raccorde
à un graphe d'états possédé et à des instances de mission indépendantes.
La couche Robot, les actions longuement actives, la hiérarchie et Java
restent suivis dans [remaining.md](remaining.md).
[Conditions natives qualifiées](docs/architecture.md#mission-conditions).

### Contrat de la tranche

- Le builder déclare les identités d'état, d'événement et de fait, un
  état initial, des fins et les transitions. Il résout les références
  et vérifie types, arités, capacités et limites avant de publier une
  définition immuable. Les instances la partagent avec leur révision.
- Un événement porte une identité et des données validées selon son
  schéma. Un fait porte une identité, un type et une valeur optionnelle
  dans l'instance. Choisir des valeurs possédées, bornées et décodables
  depuis plusieurs langages. Préciser les types de base et la manière
  d'étendre les schémas. Les vues de l'hôte vivent le temps de la lecture.
- Compiler les candidats de transition par état et événement. Prioriser
  explicitement et conserver l'ordre de déclaration en cas d'égalité.
  Réemployer les conditions et sélections natives, y compris une
  sélection par valeur typée. Une garde indéterminée peut suspendre
  l'événement prioritaire. Exposer le motif, le travail et l'état courant.
- Donner à chaque instance une file bornée, ses faits et son état actif.
  Pour cette tranche, un avancement traite au plus un événement externe.
  Préparer le résultat logique avant de retirer l'événement ou de
  changer l'état. Sous refus, laisser l'état et les faits cohérents.
  Fournir le temps et les crédits à l'appel.
- Garder les actions de domaine derrière leur futur contrat d'invocation.
  Cette tranche publie les transitions, les résultats et les faits.
  Le modèle général garde des points d'extension pour timers, états
  hiérarchiques, reprise et effets corrélés.

### Choix et limites

Le builder publie des tables triées indexées par identités d'état, de fait
et d'événement. Les transitions d'un même couple forment un intervalle,
ordonné par priorité décroissante puis déclaration. Une table dense
état × événement occuperait de la mémoire pour chaque paire absente.
Le tri prépare un accès logarithmique et des candidats contigus.

Le schéma utilise des identités fortes et des valeurs possédées de taille
fixe. Cette tranche admet l'absence de charge, les booléens, les entiers
signés de 64 bits et les réels finis. L'absence d'un fait donne une
observation indéterminée. L'égalité des valeurs est exacte et typée. Un
catalogue de schémas versionnés pourra ajouter des enregistrements bornés.
Un dictionnaire libre reporterait les erreurs aux lecteurs et un objet
hôte opaque empêcherait de connaître sa taille ou de le projeter en Java.

La sélection réutilise la lecture logique ordonnée des décisions et peut
filtrer chaque candidat par la valeur de l'événement ou d'un fait. Une
garde indéterminée garde la tête de file et expose la transition suspendue.
La comparaison de valeur est évaluée avant la condition hôte. Des écritures
déclarées sont réservées ensemble avant la publication. Une file circulaire
préallouée borne la mémoire d'instance. On traite un événement par appel,
avec une date monotone fournie par l'appelant. Le calcul et les écritures
gardent ainsi une frontière explicite avant les actions de domaine.
En fin de mission, la file se ferme et son compte restant reste observable.
Les écritures déclarées d'une transition s'appliquent dans l'ordre choisi,
y compris plusieurs écritures du même fait. La mémoire de définition et
celle des conditions sont partagées entre les instances indépendantes.
[W3C SCXML, file d'événements et sélection](https://www.w3.org/TR/scxml/#AlgorithmforSCXMLInterpretation) ·
[ROS 2, valeurs et séquences de taille bornée](https://design.ros2.org/articles/idl_interface_definition.html) ·
[BehaviorTree.CPP, ports typés](https://www.behaviortree.dev/docs/tutorial-basics/tutorial_02_basic_ports/).

### Validation et prochaine action

Le graphe, les valeurs et la publication du pas sont implémentés. Les
cinq catégories du graphe et les cinq régressions directes des conditions
passent sous Windows x64. Le cas sparse de 1 025 transitions utilise
26 crédits, aucun scratch et 272 octets retenus par instance pour deux
places de file et deux faits. Rejouer le même périmètre sous Linux et
terminer l'audit de nommage, puis consigner les résultats dans docs
avant de passer à la hiérarchie et aux délais.
