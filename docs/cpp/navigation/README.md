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

## Choose a preset

Use a fresh builder with a captured common configuration. The geometry and movement catalogue can be shared by agents with different profiles. The preset expands once into ordinary profile sections. Read the resulting values and origins before publishing the profile.

```cpp
namespace np = rgn::navigationPresets;
rgn::NavigationProfileBuilder explorer(captured, profileRevision, effectiveRevision,
                                       stagingLimits, work, memory);
auto result = explorer.preset(np::Fastest{}).build(resolutionLimits, work, memory);
if (result.profile) {
    const auto& configuration = result.profile->configuration;
    const auto& selection = configuration.values().routePreference;
    const auto origin = configuration.origins().routePreference;
    // Inspect selection and origin here, then retain the resolved profile.
}
```

| Pass to `preset(...)` | Equivalent declaration | When to use it |
| --- | --- | --- |
| `np::Balanced{}` | Inherit common settings unchanged. | Use the configured costs. This does not select the balanced clearance objective. |
| `np::Responsive{attempts}` | Copy the common smoothing selection and set `maximumAttempts`. | Bound optional trials before admission. Zero still allows validation and copying. |
| `np::Precise{target, resolution}` | Copy common execution settings and replace the three tolerances. | Both arguments are `np::Tolerances{position, velocity, time}` in host units. Each target must lie between the nonnegative observation resolution and the common tolerance. |
| `np::Natural{}` | Replace the smoothing selection with `adaptiveComfort`, retaining the common parameters. | Requires a positive trial allowance and configured adaptive following. A protected junction can leave the route unchanged. |
| `np::Fastest{}` | Set the route preference to `MovementRoutePreference{MovementRouteMode::fastest}`. | Prefer shorter travel duration among available legal movements. Search time and perceived comfort are separate concerns. |
| `np::LowMemory{search, scratch, retained, path}` | Set the search byte cap, sequence scratch and retained byte caps, and path byte cap respectively. | Bound these four pools independently. Caps may reduce capacity without changing actual usage. Zero disables a pool. |

For example, the explicit equivalent of `Fastest` on a separate builder is `builder.routing().preference(rgn::MovementRoutePreference{rgn::MovementRouteMode::fastest}).end()`. Keep a single owner for each section. A duplicate preset, an overlapping explicit profile section, missing prerequisites or a raised cap fails construction. Use a new revision for each policy. Request rights stay unchanged, so an authorized request may still override a section.

Call `smooth` with the host's movement and junction permissions before admission when smoothing is desired. Use `follow` to activate following. These stages remain explicit. A preset cannot grant permission to reshape a trajectory, invent sensor precision or retry an exhausted budget.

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

## Inspect a graph decision

For a single native plan, pass a bounded `MovementSearchObserver` to `advanceObserved` on each slice. Keep the same collector until planning ends. The ordinary `advance` path does not collect offers. An extension that only implements ordinary planning can return a route without diagnostic events.

```cpp
struct Counts final : rgn::MovementSearchObserver {
    std::uint64_t scored{}, refused{};
    std::size_t edges{};

    void evaluated(const rgn::MovementTransition&, rgn::MovementRefusal,
                   std::optional<double> score) noexcept override {
        if (score.has_value()) ++scored;
        else ++refused;
    }
    void selected(std::span<const rgn::SearchPathStep> path) noexcept override {
        edges = path.empty() ? 0 : path.size() - 1;
    }
};

Counts counts;
auto report = plan->advanceObserved(maxExpansions, counts);
```

The callbacks borrow their arguments only for the call. Keep them nonthrowing, avoid reentry and bound any copies. A zero score is valid. An absent score in an evaluation denotes physical refusal. A missing event can result from incomplete coverage or interrupted planning. Repeated evaluations of the same edge count separately. Match a selected action by its source, target and incoming action ID within the attempt. The first path entry has no incoming action.

A selected path reflects the global search objective. A cheaper local alternative may lead to a costlier route. Subsequent smoothing or steering can change the guide. Only a reconciled receipt can establish the actual effect. For a separate, explicitly budgeted query before advancing, use `inspectDepartureLinks`.

## Measure actuator response

Use [passive calibration](calibration.md) to compare confirmed movement with its reference and check estimates on a separate run.

## Schedule a planning frame

Both `NavigationPlan` and `NavigationSession` offer `advanceFrame`. The host supplies a step cap and a wall-clock duration for this call. For example, a host with 2 ms left for planning and a 64-step cap can do the following once per tick.

```cpp
using namespace std::chrono_literals;
const auto usage = session.advanceFrame({64, 2ms});
const auto state = session.report();
if (usage.stop == rgn::NavigationFrameStop::settled &&
    state.phase == rgn::NavigationSessionPhase::ready) {
    // The prepared route is now available for the usual admission checks.
}
```

The scheduler spends the remaining time on initial search or incremental repair. Each solver step includes any required candidate checks. Once the search resolves, the remaining time is available for final path assembly and physical validation. If time has run out, `validationPending` means the next frame can resume from that answer. Keep the owner and grant alive. A search result alone never authorizes motion.

- `timeLimit` and `stepLimit` leave the owner planning. A zero allowance does no work. A negative duration returns `invalidLimits`.
- `settled` tells you to read the owner report. Check readiness, failure, cancellation, coverage and any partial-route cause there. A work or memory refusal cannot be cured by supplying a longer frame.
- Scheduling is cooperative. A step, synchronous host callback or final validation may cross the deadline. Check `overran()` and `elapsed`. If deadlines are strict, bound the host operations too. Never repeat a previous command just because planning took longer than expected.

The three stage counters measure credits and duration in this call. `workLimit` and `workUsed` describe the cumulative grant, including opening and any earlier slices. With a direct `QuotaResource` upstream, `memory` gives its limit, resident bytes and high-water mark including other users of that resource. For other allocators the aggregate is absent. Detailed search and assembly peaks remain on the owner report. Avoid adding overlapping peaks.

The existing `advance(n)` remains available for deterministic step-only scheduling. For a third-party owner the default timed operation reports `unsupported`. Rebuild native consumers against the updated plan and session interfaces.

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
