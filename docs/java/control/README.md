# Smoothing, steering and execution

| Stage | Responsibility |
| --- | --- |
| Smoothing | Propose an improved prepared sequence under permissions tied to the input revision. |
| Steering | Evaluate a translation or facing preference on current observations. |
| Following | Turn the current point on a guide into a physically realizable phase. |
| Avoidance | Adjust a velocity preference using observed neighbors and the configured horizon. |
| Execution | Issue one command, then settle it with the host's observed receipt. |

## Smooth a prepared path

Configure an ordered chain in the profile. Use `then(...)` for an explicit pass and `mode()` for optional adaptive smoothing. See [the smoothing modes](modes.md#smoothing-modes).

Use `PlanSmoothing.Input` to bind the permission and desired output revision to the exact sequence. Model phase indices select models that the host allows to be edited. Fixed junctions use zero-based boundary indices. Use `allowReshape` to permit editable knots and an explicit work and input quota.

```java
var sequence = plan.smoothingRevision().orElseThrow();
var output = new Revision(sequence.identity(), sequence.revision() + 1);
var input = new PlanSmoothing.Input(
    sequence, permissionRevision, output, List.of(0L), List.of(), true,
    smoothingWork, maximumInputBytes);
var result = plan.smooth(input);
```

This example assumes phase zero exists and its model is authorized. A session also identifies its episode. Use `session.smooth(episode, input)` with its current sequence revision. For custom passes, use `SmoothingRegistry` or the host entry point and the scoped `SmoothingPass` operations.

Preserve transfer ports, explicit actions and committed events. A candidate goes through model, collision, contact, cost and quota checks. Distinguish a refused trial, a committed pass and a changed sequence. Funnel is for valid planar Ground corridors. Natural cubic smoothing requires a model that can attest its cubic reference. Try shortcuts for a Volume flight and measure physical margin again after smoothing.

## Compose steering

- Use a single primitive when the target and driving role are already known.
- Use weighted contributions for compatible preferences.
- Use a recipe to combine roles such as translation and facing, or radial and tangential motion.
- Use an ordered program when different observations select different recipes. For example, slow down and look toward a jump before takeoff, then resume normal following after support is confirmed.
- Register a custom algorithm for a host-specific preference. Its output still passes normal preparation and admission.

`SteeringRecipe.builder` assembles native roles by string key. `SteeringProgram` selects from versioned observations. Use `SteeringRegistry` and `SteeringAlgorithm` for a custom key.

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

Supply the target, pose and bounds required by the recipe. A drone can maintain a distance with a radial mode and look at an independent point. A vehicle maneuver can combine bounded braking with an alignment branch. See the [complete catalogue](recipes.md).

## Follow a guide

- **Fixed look-ahead.** Choose the distance from the body's speed, control frequency and motion model. Bound the number of phases and candidates considered and the maximum phase cost.
- **Adaptive look-ahead.** Provide a minimum distance, prediction time and maximum lateral acceleration. The fixed distance caps the adaptive choice. Curvature, the end of the guide and physical boundaries can further limit it.
- **Facing.** `OrientedFollowing` supports `TRANSLATION` and `INDEPENDENT` target modes. Supply pose and target revisions for independent facing.
- **Player input.** `PlanarControls` projects world-space preferences onto the host's input axes. Choose [planar drive](planar-drive.md) for optional feedback and turn constraints. Apply keyboard-equivalent input or camera commands in the host, then observe their effect.
- **Avoidance.** Use compatible population and motion revisions and a body envelope that covers the whole phase, including intermediate orientations.

## Observed execution

After a plan is ready, `plan.admit(executionRevision)` returns `MovementExecution`. A session has its own admission. Keep the owner open for as long as execution uses it. In this example `host.applyAndObserve` represents your actual effect and observation port.

```java
var next = execution.propose(observation, stepSeconds);
if (next.command().isPresent()) {
    var command = next.command().orElseThrow();
    var receipt = host.applyAndObserve(command);
    var updated = execution.acknowledge(receipt);
    // Traiter updated.phase(), updated.authority() et updated.issue().
}
```

Optional `samplePending(sequence, currentSource, maximumWork)` reads references from a pending advance. Read the status before using those values.

Begin, advance, transition, retarget and interrupt have different effects. Report applied only when the effect is observed, declined when confirmed, or unknown while the outcome must be reconciled. Resolve a pending command before giving the body another authority. Destruction or search cancellation does not prove a stop.

## Recover after a deviation

| Observation | Response |
| --- | --- |
| Small, eligible deviation | Propose a rejoin under configured position and velocity limits, then validate the candidate. |
| Large deviation or invalid guide | Request an interruption. Apply and acknowledge the stop before reopening from the confirmed state. |
| Stale observation or world | Reconcile the revision and apply the configured stop, wait or replan policy. |
| Unknown receipt or ownership | Reconcile the existing command and ownership before new admission. |
| End of a partial route | Confirm the holding state and use the continuation to pursue the original goal when coverage is available. |

In-phase rejoin needs explicit support and permission. Waiting as a recovery continuation occurs after an observed stop. Replanning uses a new explicit grant.
