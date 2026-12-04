# Missions, décisions et Robot

Commencez par une machine de mission pour ordonner vos tâches. Ajoutez `Robot` lorsqu'une action doit ouvrir puis suivre une session de navigation, avec le profil et le monde de votre application. Ces types appellent le runtime natif. Chargez RGN avant leurs fabriques et utilisez des propriétaires Java fermables.

## Évaluer les conditions

`MissionCondition.builder(limits, work)` propose `all`, `any`, `negate`, `exclusiveOr`, `exactlyOne`, `test` et `end`. Construisez les sous-arbres et vérifiez le résultat de `build()`. Le callback associé à une feuille donne `TRUE`, `FALSE`, `UNKNOWN` ou un refus explicite.

| Expression | Exemple |
| --- | --- |
| `all` | Batterie basse et station disponible. |
| `any` | Obstacle détecté ou trajet périmé. |
| `negate` | Rien n'indique que l'appui est présent, sous réserve de distinguer `UNKNOWN`. |
| `exclusiveOr` | Un seul des deux capteurs binaires doit être actif. |
| `exactlyOne` | Une et une seule réservation candidate doit être active. |

`MissionDecision` choisit une branche via `ifThen`, `elseIf`, `otherwise` et `onUnknown`. Les branches sont ordonnées. Un inconnu peut empêcher de sélectionner une branche de moindre priorité. Pour un robot en mouvement, la branche choisit une **intention**, par exemple demander un arrêt. L'application doit ensuite observer le résultat de cette action.

Consultez [les exemples de logique et d'ordre Java](../../../modules/rgn-java-bindings/src/test/java/rgn/JniMissionDecisionContract.java).

## Machine d'états

`StateMachine` est la définition partageable, `MissionInstance` est l'instance vivante. Déclarez les identifiants, les types d'événements et les faits. `MissionValue` fournit `UNIT`, `BOOLEAN`, `INTEGER` et `REAL`.

```java
var idle = new StateMachine.StateId(1);
var done = new StateMachine.StateId(2);
var finish = new MissionEvent.Id(1);
try (var builder = StateMachine.builder(revision, definitionLimits, work, maximumInputBytes)) {
    var built = builder.state(idle, false)
        .state(done, true)
        .initial(idle)
        .event(finish, MissionValue.Kind.UNIT)
        .transition(new StateMachine.Transition(idle, finish, done))
        .build();
    try (var definition = built.definition().orElseThrow()) {
        // Ouvrir une MissionInstance ou utiliser la définition pour un Robot.
    }
}
```

Une `Transition` peut avoir une priorité, une comparaison de fait ou de charge utile, une garde, des écritures et un mode d'entrée. Avec des états composés, `History.NONE` sélectionne le fonctionnement initial, `SHALLOW` conserve l'enfant actif et `DEEP` son historique imbriqué. `Entry.HISTORY` demande explicitement de reprendre cet historique. Un `after` planifie un événement pour un état propriétaire sur l'horloge de mission, en nanosecondes. Un `MissionSubmachine` relie les événements d'entrée et sorties déclarés. Validez le type des ports avant de partager la définition.

Pour chaque instance, publiez les faits/events documentés, appelez `advance(timeNanos, work)` et examinez la transition. Une avance qui attend une donnée ou un reçu signifie que l'application doit fournir l'événement ou résoudre l'effet. Augmenter la fréquence d'appel sans nouvelle observation ne change pas la couverture.

## Actions et ressources

`MissionActionPlan.builder(...)` déclare les schémas d'entrée/sortie, les ressources et une composition avec `sequence`, `parallel`, `invoke` et `end`. `MissionActionRun` représente une exécution d'action. L'entrée `StateMachine.Builder.act` relie une transition à un plan d'actions et à ses écritures/sorties.

| Reçu | Utilité |
| --- | --- |
| `ACCEPTED` | L'hôte a accepté l'effet décrit par un ordre. |
| `REJECTED` | L'ordre a été refusé selon la procédure attendue. |
| `SUCCEEDED` | L'action a terminé avec son résultat qualifié. |
| `FAILED` | L'action a terminé en échec. |
| `CANCELLED` | L'hôte a confirmé son annulation. |

Corrélez le reçu au ticket et à son propriétaire. `START` et `STOP` sont les deux types d'ordres. Une instance peut attendre un reçu, une ressource exclusive ou sa limite de concurrence. Vérifiez le rapport d'attente et gardez le propriétaire jusqu'à règlement.

[Schémas, annulation et conflits](../../../modules/rgn-java-bindings/src/test/java/rgn/JniMissionActionContract.java) ·
[Transitions et hiérarchie](../../../modules/rgn-java-bindings/src/test/java/rgn/JniMissionMachineContract.java).

## Ouvrir un Robot

```java
var opened = Robot.builder(owner, body)
    .mission(machine)
    .usingProfile(profile)
    .in(navigationContext)
    .host(robotHost)
    .navigationActions(movementResource, moveToAction)
    .open(robotLimits, setupWork, startNanos);
try (var robot = opened.robot().orElseThrow()) {
    // Alimenter la boucle avec les faits, observations et reçus de l'hôte.
}
```

Le profil et le contexte doivent donner les sections et capacités nécessaires à la session. `RobotHost` transforme un ordre de navigation en départ, but, révisions et entrée de monde. Le robot avance la planification et peut préparer le suivi. L'hôte applique les commandes renvoyées par `proposeMovement` et les règle avec `receiveMovement`. Les autres actions utilisent `nextAction` et `receiveAction`. Un ordre de mission et une commande de mouvement ont des identités distinctes.

**Situation.** Une mission déclenche une inspection avec deux sous-tâches. D'abord le robot doit rejoindre l'entrée. Ensuite une action capteur peut se lancer durant un maintien. Les transitions écoutent les reçus réellement obtenus. Si le passage se ferme pendant l'approche, publiez le changement hôte et appliquez la politique de réparation ou de stop. Une annulation de mission ne suffit pas à libérer un corps qui applique encore une commande.

Choisissez des limites différentes pour la définition, les faits et événements d'instance, la recherche, la validation physique, les actions et le transport JNI. Observez `robot.navigation()` et `pendingMovement()` pour comprendre à quelle étape un cycle attend. Fermez le robot après avoir réglé les commandes et les reçus.

[Exemple Robot complet avec le DSL](../../../modules/rgn-java-bindings/src/test/java/rgn/JniMissionRobotContract.java) ·
[Interface RobotHost](../../../modules/rgn-java-bindings/src/main/java/rgn/mission/RobotHost.java).
