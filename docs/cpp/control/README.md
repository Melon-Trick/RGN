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

Call `NavigationPlan::smooth` or `NavigationSession::smooth` with the registry, `SmoothingPermissions`, output revision and a separate grant. Permissions identify editable models, fixed boundaries and reshape rights. Rebind permissions after repair. Register custom passes with `SmoothingRegistry` and use the operations exposed through `SmoothingPass`.

Preserve transfer ports, explicit actions and committed events. A candidate goes through model, collision, contact, cost and quota checks. Distinguish a refused trial, a committed pass and a changed sequence. Funnel is for valid planar Ground corridors. Natural cubic smoothing requires a model that can attest its cubic reference. Try shortcuts for a Volume flight and measure physical margin again after smoothing.

## Compose steering

- Use a single primitive when the target and driving role are already known.
- Use weighted contributions for compatible preferences.
- Use a recipe to combine roles such as translation and facing, or radial and tangential motion.
- Use an ordered program when different observations select different recipes. For example, slow down and look toward a jump before takeoff, then resume normal following after support is confirmed.
- Register a custom algorithm for a host-specific preference. Its output still passes normal preparation and admission.

`SteeringRecipeBuilder` assembles roles. `SteeringProgramBuilder` selects recipes by guards and optional fallback. Register custom keys, validators and roles with `SteeringRegistry::add`.

```cpp
rgn::SteeringRecipeBuilder recipeBuilder(recipeLimits, setupWork, memory);
auto built = recipeBuilder
    .linear(rgn::steeringAlgorithms::arrive)
    .facing(rgn::steeringAlgorithms::lookAhead)
    .build(steeringRegistry);
```

Supply the target, pose and bounds required by the recipe. A drone can maintain a distance with a radial mode and look at an independent point. A vehicle maneuver can combine bounded braking with an alignment branch. See the [complete catalogue](recipes.md).

## Follow a guide

- **Fixed look-ahead.** Choose the distance from the body's speed, control frequency and motion model. Bound the number of phases and candidates considered and the maximum phase cost.
- **Adaptive look-ahead.** Provide a minimum distance, prediction time and maximum lateral acceleration. The fixed distance caps the adaptive choice. Curvature, the end of the guide and physical boundaries can further limit it.
- **Facing.** `PathFacingTarget::translation` uses the translation target. `independent` takes a separate observed target. Supply pose and target revisions for independent facing.
- **Player input.** The planar controls API projects world-space preferences onto the host's input axes. Use [planar drive](planar-drive.md) for optional feedback and turn constraints. Apply keyboard-equivalent input or camera commands in the host, then observe their effect.
- **Avoidance.** Use compatible population and motion revisions and a body envelope that covers the whole phase, including intermediate orientations.

## Observed execution

A ready plan transfers its proposal once through `execution(revision)`. A session retains its execution authority. Keep the world, grant and resource alive according to the selected ownership overload.

1. Provide the latest `MovementObservation` with body, source, time, revision, state and ownership.
2. Call `propose(observation, step)`. Read the report and optional command. Apply the command once through the correct body.
3. Produce an `ExecutionReceipt` for the same execution and sequence. Call `acknowledge` with the observed result.
4. Read `arrival()` or `stopped()` for confirmed outcomes.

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
