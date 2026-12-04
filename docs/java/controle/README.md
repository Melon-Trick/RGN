# Lissage, steering et exécution

Le plan organise les mouvements, le lissage remodèle une proposition et le steering choisit une préférence. Votre hôte reste chargé d'appliquer les commandes avec la physique réelle et de produire les reçus observés.

## Lissage d'un plan ou d'une session

Déclarez les passes dans `NavigationProfile.Builder.smoothing(parameters)`. Utilisez `then(...)` pour une passe fixe, ou `mode()` pour demander une passe adaptative `OPTIMAL`. Une application Ground simple peut fournir `PlanSmoothing.Settings` à son `GroundProfile`. Les [modes et leurs limites](modes.md) décrivent les autres choix.

Le traitement utilise une permission liée à la séquence exacte. Les indices `modelPhases` désignent des phases qui identifient les modèles autorisés, et `fixedJunctions` désigne les frontières à préserver. Les indices commencent à zéro. L'option `allowReshape` donne l'autorisation de déplacer les nœuds intérieurs quand la passe le demande. Le grant du lissage et les limites de transport sont explicites.

```java
var sequence = plan.smoothingRevision().orElseThrow();
var output = new Revision(sequence.identity(), sequence.revision() + 1);
var input = new PlanSmoothing.Input(
    sequence, permissionRevision, output, List.of(0L), List.of(), true,
    smoothingWork, maximumInputBytes);
var result = plan.smooth(input);
```

Cette sélection suppose que la phase zéro existe et que son modèle est bien autorisé par l'hôte. Une session fournit aussi un identifiant d'épisode, à reprendre dans `session.smooth(episode, input)`. Vérifiez le statut, le bit de commit et le bit indiquant un changement. Relisez la séquence courante après publication. Une passe qui refuse un raccourci peut réussir en conservant l'entrée. Un épuisement de mémoire/travail donne un refus transactionnel.

Pour une passe maison, enregistrez une clé dans `SmoothingRegistry` ou utilisez l'entrée de lissage hôte correspondante. Le callback `SmoothingPass` utilise les opérations natives pour inspecter les phases, garder, raccourcir ou proposer des nouveaux nœuds. Ce prêt expire au retour. Vérifiez les révisions d'une séquence réparée avant de réutiliser une sélection.

[Contrat Ground Funnel](../../../modules/rgn-java-bindings/src/test/java/rgn/GroundContract.java) ·
[Tests de la courbe naturelle et du lissage adaptatif](../../../modules/rgn-java-bindings/src/test/java/rgn/NaturalCubicContract.java).

## Steering avec recette et programme

Une recette sélectionne les clés par axe. Le runtime vérifie leurs rôles ainsi que les observations fournies. Une composition pondérée convient à plusieurs préférences admissibles sur l'axe concerné. Un programme choisit une recette par gardes ordonnées et peut avoir une branche de secours. Utilisez-le pour une décision locale au moment de proposer une phase.

```java
var built = SteeringRecipe.builder(recipeLimits)
    .linear("rgn.arrive")
    .facing("rgn.look-ahead")
    .build();
try (var recipe = built.recipe().orElseThrow()) {
    // Configurer le profil qui utilisera cette recette.
    builder.steering(steeringSettings).recipe(recipe).end();
    // Résoudre le profil en gardant les propriétaires nécessaires ouverts.
}
```

Pour un algorithme hôte, créez un `SteeringRegistry`, ajoutez une clé avec un `SteeringAlgorithm` et son rôle, puis construisez la recette avec ce registre. La clé reste une chaîne extensible et les enums décrivent les ensembles fermés, comme les rôles ou les modes adaptatifs. Chargez la bibliothèque JNI avant de créer les services qui en dépendent.

Scénarios usuels :

- Un avatar regarde son point d'arrivée pendant le dernier saut. Sélectionnez une recette de translation et de regard indépendant, avec des cibles et une observation de pose cohérentes.
- Un drone suit une cible à distance. Utilisez le rôle radial pour la marge et le regard indépendant pour garder la cible dans le champ.
- Un véhicule entre sur une place étroite. Gardez une phase d'approche avec limites de freinage et une branche spéciale pour aligner l'orientation avant l'admission.
- Un joueur est piloté par axes. Utilisez `PlanarControls` pour exprimer le mouvement monde dans son repère de commande. L'adaptateur hôte applique les entrées, la caméra et les effets permis par le jeu, puis lit le résultat.

Voyez [le catalogue des stratégies](modes.md) et les [contrats de recettes et programmes](../../../modules/rgn-java-bindings/src/test/java/rgn/ProfileProgramContract.java).

## Suivi et regard

`PathFollowing` prépare la combinaison d'un guide, d'un modèle et de ses permissions. `OrientedFollowing` ajoute une pose de référence et le choix `TRANSLATION` ou `INDEPENDENT` pour la cible de regard. Configurez via la sous-chaîne `following` du profil. Une distance fixe donne un comportement prévisible. Une anticipation `adaptive(...)` combine une distance minimale, un temps de prévision, une borne fixe et une limite latérale. Elle peut resserrer l'anticipation dans un virage.

Le guide appartient à la séquence. Les points intérieurs, frontières et transitions protégés doivent rester cohérents. Si vous configurez un évitement local, préparez un snapshot compatible avec la version de l'observation. Choisissez l'enveloppe qui couvre la phase entière, y compris les poses intermédiaires.

## Exécution observée

Après un plan prêt, `plan.admit(executionRevision)` fournit l'interface `MovementExecution`. La session possède sa propre admission. Gardez le propriétaire duquel dépend l'exécution ouvert.

Extrait de la boucle hôte. `applyAndObserve` est votre port d'application, renvoyant un `MovementExecution.Receipt` corrélé.

```java
var next = execution.propose(observation, stepSeconds);
if (next.command().isPresent()) {
    var command = next.command().orElseThrow();
    var receipt = host.applyAndObserve(command);
    var updated = execution.acknowledge(receipt);
    // Traiter updated.phase(), updated.authority() et updated.issue().
}
```

`samplePending(sequence, currentSource, maximumWork)` permet de lire les références d'une commande advance encore en attente. Lisez le statut avant d'utiliser les points. Les commandes `BEGIN`, `ADVANCE`, `TRANSITION`, `RETARGET` et `INTERRUPT` répondent à des effets distincts. Renvoyez `APPLIED` seulement avec l'observation de l'effet, `DECLINED` pour le refus confirmé, et `UNKNOWN` si son résultat est incertain. Évitez toute réapplication d'une commande en double. Tant que le reçu n'est pas résolu, ne donnez pas le corps à un autre plan.

| Situation | Option |
| --- | --- |
| Petit écart autorisé | Lancer un essai de raccord, sous la politique de récupération et contrôles physiques. |
| Écart large | Appeler `requestInterruption()` et traiter la prochaine commande d'arrêt jusqu'au reçu. |
| Observation obsolète | S'abstenir de publier une commande sur cette observation. Réconcilier la révision et appliquer la politique de récupération. |
| Arrêt établi | Lire `stopped(...)` et l'utiliser pour ouvrir une continuation avec état et révisions à jour. |
| Destination atteinte | Lire l'arrivée confirmée dans le rapport. Une continuation partielle a son indication propre. |

[L'exemple testé de boucle d'exécution](../../../modules/rgn-java-bindings/src/test/java/rgn/GroundExecutionContract.java) applique les commandes, échantillonne les références, traite les reçus et vérifie l'arrivée.
