# Profiles, DSL and planning

## Compose a profile

Use `NavigationBuilder` for a single attempt. Use `NavigationProfileBuilder` with a captured configuration and `NavigationContext` for multiple attempts. The captured inputs own the commonly used geometry, provider configuration and registries.

1. Define common search, preparation, sequence, execution and output limits.
2. Select allowed movement keys and override individual sections through the profile. A missing override inherits existing settings. An explicit zero keeps its normal meaning.
3. Declare which sections may be overridden by a request. Keep policy, capability and actual selected values separate.
4. Resolve the profile. Inspect effective settings, provenance and any refusal before publishing it. Use a new snapshot when changing a profile used by live owners.

The following fragment assumes an initialized builder and application-supplied settings. The routing subchain configures a search and repair strategy. The smoothing subchain selects an ordered list of passes.

```cpp
builder.routing()
    .domains(rgn::NavigationRoutingDomains::ground)
    .search(rgn::searchAlgorithms::aStar, SEARCH_LIMITS)
    .repair(rgn::searchAlgorithms::dStarLite, REPAIR_LIMITS, REPAIR_REVISION)
    .end()
    .smoothing(SMOOTHING_PARAMETERS)
    .then(rgn::smoothingAlgorithms::groundFunnel)
    .end();
auto profileBuild = builder.build(RESOLUTION_LIMITS, setupWork, memory);
```

## Open a plan or session

A context keeps reusable inputs. Each agent request carries its own state, goal, world and grant. This request opens a plan without applying effects.

```cpp
auto result = context.agent(body)
    .usingProfile(profile)
    .in(currentWorld)
    .from(initial)
    .goal(destination)
    .open(requestRevision, attemptWork, memory);
```

Check the build result, then call `advance(maximumExpansions)` in slices. Read `prepared()` only when the plan is ready. Set `planning(planningSnapshot)` and call `openSession` with `NavigationSessionRevisions` for incremental repair. Keep the live world and planning snapshot separate.

## Plan across Ground and Volume

Populate `NavigationSourceComposition` with the Ground mesh and sampler provider, the Volume and variants, and each placement. Declare `NavigationSourceTransfer` entries using port table indices, a catalogue key and an allowed duration. Capture the composition through `NavigationBuilder::composition`. Tag the endpoints through `from(NavigationSourceDomain::ground, state)` or its Volume equivalent and do the same for `goal`.

For a floor–air–roof route, define the Ground and Volume states of each transition and validate departure, clearance and landing. Ground endpoints can use a route through Volume. Protect transfer points in the [smoothing permissions](../control/README.md#smooth-a-prepared-path).

## Choose a search algorithm

| Algorithm | C++ selection | How it searches and when to use it |
| --- | --- | --- |
| Dijkstra | `searchAlgorithms::dijkstra` | Orders by cumulative cost. Use with arbitrary nonnegative edge costs or as a baseline. |
| A* | `searchAlgorithms::aStar` | Combines cost so far with an admissible lower bound to the goal. Zero is a safe heuristic when no tighter bound is known. |
| Theta* | `searchAlgorithms::thetaStar` | Checks eligible shortcuts during relaxation. Use a Volume source that supports the shortcut protocol. |
| Lazy Theta* | `searchAlgorithms::lazyThetaStar` | Defers optimistic shortcut checks until processing a state. Compare it with Theta* and A* plus smoothing if validation is expensive. |
| LPA* | `searchAlgorithms::lpaStar` | Updates labels after localized graph edits. Use for repeat searches with stable states. |
| D* Lite | `searchAlgorithms::dStarLite` | Repairs a goal-directed graph as costs change or the start moves. Useful for an agent discovering obstacles while traveling. |
| D* | `searchAlgorithms::dStar` | Provides a distinct incremental propagation strategy under the same graph revision contract. |

Edges and heuristics must be finite and nonnegative. The kernel compares exact sums of the supplied binary floating-point costs and rounds for reports. Queue priority only breaks specific ties. Exhausting a known graph differs from missing data or running out of resources. Any-angle search requires an appropriate source and validated movements. Its guarantees depend on the discrete graph and the permitted shortcuts.

## Choose a corridor objective

| Mode | Objective |
| --- | --- |
| `MovementRouteMode::fastest` | Minimize the sum of prepared phase durations. |
| `MovementRouteMode::clearance` | Penalize a shortfall from the desired clearance beyond the swept body. The penalty saturates at zero once sufficient margin is reached. |
| `MovementRouteMode::balanced` | Combine duration with a weighted clearance shortfall. |
| `MovementRouteObjective` | Score an admissible movement with a deterministic, nonnegative host objective. |

Clearance modes need conservative margin information from the host. A preference can choose a wider route among admissible options. Validate the body's swept envelope even on that route. Keep the search score separate from the cost of the published movement sequence.

## Repair or restart

A session requires a repair configuration, stable canonical state IDs and a compatible change set. When a door closes:

1. Publish new graph and planning revisions. Include every affected canonical state, or a conservative superset, in a versioned set built with `SearchChangeSetBuilder`.
2. Submit repair against the correct source identity. Inspect its outcome and commit status. A repaired proposal does not settle a movement already in progress.
3. Admit a subsequent phase from the actual observation. If repair cannot map remeshed state IDs, open a fresh source and attempt.
4. If the body is engaged, handle [recovery and interruption](../control/README.md#recover-after-a-deviation) before handing it to a new plan.

## Rank destinations and handle partial coverage

- `AgentPlanRequest::rank` evaluates several destinations from the declared origin under one request grant. Use it in place of a single goal and inspect its report before choosing a candidate.
- Destination fields and tables share revision-qualified information for recurring goals. Each agent keeps its own plan and authority.
- A partial route can end at an admitted holding state when the selected policy permits disconnected topology, missing data or either. Read the cause and preserve the original goal. Resume from a confirmed stop when more data is available.
- Use [regional streaming](../coordination/README.md) for a world larger than the physically resident area.

## Add a strategy

Use `SearchRegistry::create` and `SearchQuery` for raw search on a host graph. A `SearchSpace` supplies revision, state evaluation, transitions and coverage. Respect the sink's stopping signal and distinguish incomplete expansion from no successor. Custom factories use their registered keys, quotas and lifetime contracts. Connect the registry to the DSL so application profiles can select its strategies while retaining normal physical admission.
