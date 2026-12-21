# Profiles, DSL and planning

## Compose a profile

Use `GroundProfile.profile()` with `GroundNavigation` for a first Ground integration. Resolve a named Ground profile when you want to reuse one specialized setup. Use `NavigationProfile.profile(ProfileComposition.Settings)` for shared profiles and `NavigationContext` for reusable geometry, registries and sources.

1. Define common search, preparation, sequence, execution and output limits.
2. Select allowed movement keys and override individual sections through the profile. A missing override inherits existing settings. An explicit zero keeps its normal meaning.
3. Declare which sections may be overridden by a request. Keep policy, capability and actual selected values separate.
4. Resolve the profile. Inspect effective settings, provenance and any refusal before publishing it. Use a new snapshot when changing a profile used by live owners.

The following fragment assumes an initialized builder and application-supplied settings. The routing subchain configures a search and repair strategy. The smoothing subchain selects an ordered list of passes.

```java
builder.routing()
    .search(SearchStrategy.A_STAR, searchLimits)
    .repair(repair)
    .preference(CorridorPreference.fastest())
    .end()
    .smoothing(smoothingParameters)
    .then(PlanSmoothing.Strategy.GROUND_FUNNEL)
    .end();
```

## Choose a preset

The Java builder sends a typed declaration to the C++ profile resolver. Each resolved snapshot can serve multiple attempts. Use a new revision for another policy. The following example assumes a catalogue selection and budgets supplied by the application.

```java
try (var builder = NavigationProfile.profile(compositionSettings)
        .movements(selection)
        .routing(SearchStrategy.A_STAR)
        .execution(physics)
        .limits(limits)
        .preset(new NavigationPreset.Fastest());
     var profile = builder.resolve(catalogueRevision)) {
    var grant = new NavigationProfile.TuningLimits(keyBytes, passes, weights, work);
    var read = profile.tuning(grant);
    if (read.status() == Status.READY) {
        var effective = read.tuning().orElseThrow();
        var preference = effective.routePreference();
        var pathCap = effective.maximumPathBytes();
        // Inspect the copied values or open a plan with profile here.
    }
}
```

| Preset | Effective settings and requirements |
| --- | --- |
| `new NavigationPreset.Balanced()` | Inherit the common configuration, including its cost objective. |
| `new NavigationPreset.Responsive(attempts)` | Keep the common smoothing chain and cap its trials. Zero skips optional attempts. Validation and copying still have costs. |
| `new NavigationPreset.Precise(target, resolution)` | Supply two `NavigationPreset.Tolerances(position, velocity, time)` records in host units. Each target must be at least the nonnegative measurement resolution and at most the common tolerance. Sampling and recovery settings stay intact. |
| `new NavigationPreset.Natural()` | Select adaptive comfort smoothing. Configure common smoothing with a positive trial allowance and following with `PathFollowing.AdaptiveSettings`. Protected junctions remain fixed. |
| `new NavigationPreset.Fastest()` | Select the same duration objective as `builder.routing().preference(CorridorPreference.fastest()).end()`. A faster action can cost more under the movement's own scoring rule. |
| `new NavigationPreset.LowMemory(search, scratch, retained, path)` | Cap search bytes, sequence scratch bytes, retained sequence bytes and path bytes separately. Zero disables a pool. An exhausted budget can refuse a trip. |

Use exactly one owner for each changed profile section. A second preset, an overlapping explicit declaration, an increased cap or an absent prerequisite is rejected. Request permissions remain independent. Smoothing and following still require their usual admission calls and host permissions.

`tuning` returns the effective planning values for these sections, including any authorized request changes. It spends a separate inspection grant. Check the returned status before reading the optional result. Keep this inspection outside the tick loop. The profile and its JNI library must use the same binding revision.

## Open a plan or session

A context keeps reusable inputs. Each agent request carries its own state, goal, world and grant. This request opens a plan without applying effects.

```java
try (var request = context.agent(body, agentLimits)) {
    request.usingProfile(profile).in(currentWorld).from(initial).goal(destination);
    try (var plan = request.open(requestRevision, work)) {
        var report = plan.report();
        while (report.status() == Status.PLANNING) {
            report = plan.advance(64);
        }
        // Lire le rapport et les phases. L'admission constitue l'étape suivante.
    }
}
```

Use `try` with the context and its native dependents. Inspect `report()` and phases after `READY`. Configure `planning(snapshot)` when opening a session with `openSession`. Keep the live world and planning snapshot separate.

## Measure actuator response

Use [passive calibration](calibration.md) to compare confirmed movement with its reference and check estimates on a separate run.

## Schedule a planning frame

Use `advanceFrame` on a native-backed plan or incremental session to let the kernel spend a time allowance across solver steps and final physical validation. This example gives the current session up to 64 steps and 2 ms of native planning time.

```java
var limits = new NavigationFrame.Limits(64, 2_000_000L);
var result = session.advanceFrame(limits);
var frame = result.frame();
var status = result.report().plan().status();
if (frame.stop() == NavigationFrame.Stop.SETTLED && status == Status.READY) {
    // Continue with the usual admission checks.
}
```

For a static plan, read `result.report().status()`. A step or time limit keeps the owner planning. Use the same handle next tick. If `validationPending()` is true the solver has answered and physical preparation still needs time. Never issue movement on the strength of the solver result alone. Check the owner report for no path, incomplete coverage, resource failure and cancellation.

The deadline is cooperative. `elapsedNanos()` measures the native planning call, including callbacks. It excludes Java report construction and application scheduling. One solver step or final validation may cross the deadline. Use `overran()` to detect it. Zero steps or time pauses work. Negative steps are rejected by the limits constructor. A negative duration returns `INVALID_LIMITS`.

The `preparation()`, `repair()` and `validation()` counters are deltas for this call. Initial search and repair include candidate checks. Validation covers the final sequence. `workLimit()` and `workUsed()` describe the cumulative planning grant. The optional `memory()` holds the owner's native byte cap, live bytes and peak. It excludes Java heap and external geometry.

Use `advance(n)` for step-only scheduling. Check for `UNSUPPORTED` on a native handle without a timed planner. Third-party implementations of the Java interfaces can explicitly support the operation. Their default method throws `UnsupportedOperationException`.

## Plan across Ground and Volume

The Volume DSL takes a `VolumeNavigation.World`, variants, a `VolumeHost` and volume attempt limits.

```java
try (var plan = new VolumeNavigation().agent(body)
         .usingProfile(profile)
         .in(volumeWorld)
         .variants(variants)
         .from(initial)
         .goal(goal)
         .open(revision, volumeHost, volumeLimits)) {
    // Avancer par tranches, puis inspecter et admettre la proposition.
}
```

For a two-transfer journey, `MixedNavigation` connects `groundSource`, `groundMovements`, `volumeMovements` and `through(outbound, inbound)`. For arbitrary transfers, capture a `NavigationSourceComposition` in a context and tag start and goal with their domains.

For a floor–air–roof route, define the Ground and Volume states of each transition and validate departure, clearance and landing. Ground endpoints can use a route through Volume. Protect transfer points in the [smoothing permissions](../control/README.md#smooth-a-prepared-path).

## Choose a search algorithm

| Algorithm | Java selection | How it searches and when to use it |
| --- | --- | --- |
| Dijkstra | `SearchStrategy.DIJKSTRA` or `rgn.dijkstra` | Orders by cumulative cost. Use with arbitrary nonnegative edge costs or as a baseline. |
| A* | `SearchStrategy.A_STAR` or `rgn.astar` | Combines cost so far with an admissible lower bound to the goal. Zero is a safe heuristic when no tighter bound is known. |
| Theta* | `rgn.thetastar` through `routing().search(...)` | Checks eligible shortcuts during relaxation. Use a Volume source that supports the shortcut protocol. |
| Lazy Theta* | `rgn.lazythetastar` | Defers optimistic shortcut checks until processing a state. Compare it with Theta* and A* plus smoothing if validation is expensive. |
| LPA* | `IncrementalStrategy.LPA_STAR` | Updates labels after localized graph edits. Use for repeat searches with stable states. |
| D* Lite | `IncrementalStrategy.D_STAR_LITE` | Repairs a goal-directed graph as costs change or the start moves. Useful for an agent discovering obstacles while traveling. |
| D* | `IncrementalStrategy.D_STAR` | Provides a distinct incremental propagation strategy under the same graph revision contract. |

Edges and heuristics must be finite and nonnegative. The kernel compares exact sums of the supplied binary floating-point costs and rounds for reports. Queue priority only breaks specific ties. Exhausting a known graph differs from missing data or running out of resources. Any-angle search requires an appropriate source and validated movements. Its guarantees depend on the discrete graph and the permitted shortcuts.

## Choose a corridor objective

| Mode | Objective |
| --- | --- |
| `CorridorPreference.fastest()` | Minimize the sum of prepared phase durations. |
| `CorridorPreference.clearance(margin)` | Penalize a shortfall from the desired clearance beyond the swept body. The penalty saturates at zero once sufficient margin is reached. |
| `CorridorPreference.balanced(margin, weight)` | Combine duration with a weighted clearance shortfall. |
| `CorridorObjective` | Score an admissible movement with a deterministic, nonnegative host objective. |

Clearance modes need conservative margin information from the host. A preference can choose a wider route among admissible options. Validate the body's swept envelope even on that route. Keep the search score separate from the cost of the published movement sequence.

## Repair or restart

A session requires a repair configuration, stable canonical state IDs and a compatible change set. When a door closes:

1. Publish new graph and planning revisions. Include every affected canonical state, or a conservative superset, in `NavigationSession.Change` and the supplied IDs.
2. Submit repair against the correct source identity. Inspect its outcome and commit status. A repaired proposal does not settle a movement already in progress.
3. Admit a subsequent phase from the actual observation. If repair cannot map remeshed state IDs, open a fresh source and attempt.
4. If the body is engaged, handle [recovery and interruption](../control/README.md#recover-after-a-deviation) before handing it to a new plan.

## Rank destinations and handle partial coverage

- `AgentPlanRequest.rank` evaluates several destinations from the declared origin under one request grant. Use it in place of a single goal and inspect its report before choosing a candidate.
- `DestinationField` and `DestinationTable` share revision-qualified information for recurring goals. Each agent keeps its own plan and authority.
- A partial route can end at an admitted holding state when the selected policy permits disconnected topology, missing data or either. Read the cause and preserve the original goal. Resume from a confirmed stop when more data is available.
- Use [regional streaming](../coordination/README.md) for a world larger than the physically resident area.

## Add a strategy

Use `SearchQuery.open(...)` and `SearchRegistry` for raw search on a host graph. A `SearchSpace` supplies revision, state evaluation, transitions and coverage. Respect the sink's stopping signal and distinguish incomplete expansion from no successor. Custom factories use their registered keys, quotas and lifetime contracts. Connect the registry to the DSL so application profiles can select its strategies while retaining normal physical admission.
