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

Des références d'état préindexées évitent de sonder une collection entière
à chaque événement. Des identités typées évitent de confondre événement,
état et fait. Un dictionnaire libre simplifierait la première écriture,
avec des erreurs retardées à chaque consommateur. Une valeur hôte
opaque sans taille ni schéma empêcherait de vérifier les quotas et la
projection. La forme retenue doit pouvoir évoluer avec des schémas
déclarés. La tranche admet des pas bornés et explicites.
[W3C SCXML, file d'événements et sélection](https://www.w3.org/TR/scxml/#AlgorithmforSCXMLInterpretation) ·
[ROS 2, valeurs et séquences de taille bornée](https://design.ros2.org/articles/idl_interface_definition.html) ·
[BehaviorTree.CPP, ports typés](https://www.behaviortree.dev/docs/tutorial-basics/tutorial_02_basic_ports/).

### Validation et prochaine action

Définir l'identité des valeurs typées, l'index de transitions et le
contrat de publication du pas natif. Exercer cinq catégories.
Validation de la définition, ordre des transitions, isolement de
plusieurs instances, types des données et refus sous quota.
Rejouer les tests de conditions dont la machine dépend et mesurer
le coût de dispatch ainsi que la mémoire par instance. Consigner
le résultat dans docs avant de passer à la hiérarchie et aux délais.
