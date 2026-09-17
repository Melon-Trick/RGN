# BeyondTheStars Native Plugin SDK

The Native Plugin SDK lets an application extend the navigation stack without
linking plugin code into `BeyondTheStars::Native` and without exposing C++ ABI,
STL, allocator, exception or compiler-specific vtable contracts across the
shared-library boundary.

## Integration model

Plugin shared libraries compile against the header-only target:

```cmake
find_package(BeyondTheStars CONFIG REQUIRED)

add_library(my_navigation_plugin MODULE plugin.c)
target_link_libraries(my_navigation_plugin PRIVATE BeyondTheStars::PluginSDK)
set_target_properties(my_navigation_plugin PROPERTIES PREFIX "")
```

The host application links the runtime normally:

```cmake
target_link_libraries(my_application PRIVATE BeyondTheStars::Native)
```

A plugin exports one C entry point:

```c
#include <beyond_the_stars/plugin_api.h>

BTS_PLUGIN_EXPORT BtsPluginStatus BTS_PLUGIN_CALL bts_plugin_get_descriptor(
    BtsPluginDescriptor* descriptor) {
    BtsPluginDescriptor value = BTS_PLUGIN_DESCRIPTOR_INIT;
    value.id = (BtsPluginStringView)BTS_PLUGIN_STRING_LITERAL(
        "studio.project.navigation");
    value.name = (BtsPluginStringView)BTS_PLUGIN_STRING_LITERAL(
        "Project navigation extensions");
    value.version_major = 1;
    value.capabilities = BTS_PLUGIN_CAPABILITY_PLANNER;
    value.load = load_plugin;
    *descriptor = value;
    return BTS_PLUGIN_SUCCESS;
}
```

The application owns the registries and explicitly gives the host the layers
that plugins may extend:

```cpp
NavigationPlannerRegistry planners;
NavigationCostRegistry costs;
NavigationConstraintRegistry constraints;
NavigationHeuristicRegistry heuristics;
NavigationProviderRegistry providers;
NavigationActionSystem actions;
NavigationMotionModelRegistry motionModels;

NavigationPluginHost plugins({
    &planners, &costs, &constraints, &heuristics, &providers, &actions,
    &motionModels});

const NavigationPluginLoadResult loaded = plugins.load(pluginPath);
```

There is no process-global plugin manager or service locator. Multiple worlds
may own independent hosts and registry sets.

## Extension points

| Layer | Capability | Native integration |
|---|---|---|
| World construction | `GEOMETRY` | Read-only `GeometryProvider` adapter |
| Direct planning | `PLANNER` | `NavigationPlannerRegistry` |
| Traversal policy | `TRAVERSAL_COST` | `NavigationCostRegistry` |
| Traversal policy | `CONSTRAINT` | `NavigationConstraintRegistry` |
| Search policy | `HEURISTIC` | `NavigationHeuristicRegistry` |
| Navigation domain | `PROVIDER` | `NavigationProviderRegistry` |
| Runtime transition | `ACTION` | `NavigationActionSystem` |
| Physical movement | `MOTION_MODEL` | `NavigationMotionModelRegistry` |

Planners receive a read-only volume view with bounds, dimensions, revision,
occupancy, clearance and voxel-center queries. They append value-based path
points through a host-owned writer. No internal `Volume`, `Path`, container or
allocator crosses the ABI.

Plugin API 1.3 appends a checked revision callback. An error cannot be accepted
as revision zero by the shared caches and route publication guards. Native ABI
1.40 exposes retained host providers in C and Java through the same adapter;
see [host providers and limits](host_navigation_providers.md).

Plugin API 1.2 appends the complete value policy to path requests and adds copied query
capabilities plus a revision callback to provider descriptors. The host rejects attached
native policies/observers until invocation ports exist; selecting plugin policies for built-in
planners remains supported. See the [query contract and remaining ports](plugin_query_contract.md).

Query callbacks also receive cooperative cancellation and their remaining
deadline budget. A plugin used by the asynchronous scheduler must check those
controls during long searches.

Motion-model callbacks receive versioned value snapshots for transform,
velocities, controls and environment. They return the next state plus linear
and angular acceleration, traction use, rollover risk and stall state. Model
identifiers are application-wide stable non-zero integers; registration is
rejected on collision instead of silently replacing an existing model.

## Compatibility contract

- Plugin and host API majors must match.
- A plugin may require a minor version no newer than the host minor.
- Every extensible descriptor, request and callback table starts with
  `struct_size` and `struct_version`; fixed value types remain plain C values.
- New fields are appended; existing fields never change meaning or width.
- Statuses, handles, identifiers and capability masks use fixed-width integers.
- Plugin IDs are stable ASCII identifiers, not display names or filesystem paths.
- Plugins must declare exactly the capabilities registered during `load`.

`plugin_api.h` is the only binary contract. The C++ host facade may evolve under
the normal native library versioning policy without changing an already-built
plugin ABI.

## Transaction and lifetime rules

Loading is atomic. The host validates the library, exported symbol, API version,
metadata and every extension descriptor. If any callback or registration fails,
all earlier registrations from that load are rolled back before the library is
released.

Registration callbacks and the `BtsPluginHostApi` table are valid only for the
duration of the plugin's synchronous `load` callback. Request, volume, writer
and action-context pointers are similarly callback-scoped and must never be
retained. The host does not hold its discovery lock while calling plugin code or
registry event sinks, so those callbacks may safely inspect host metadata.

Unloading first refuses active action callbacks, then detaches every registry
entry. Resolved providers, geometry sources and compiled query pipelines own a
lease on the shared library. They remain safe after detachment; the plugin's
`unload` callback and operating-system library release occur only after the last
lease disappears. New lookups cannot obtain an extension once detachment has
completed.

Once plugin initialization starts, the host calls the optional `unload`
callback even when `load` later fails. Plugins should use it to release any
partially initialized state as well as normally initialized state.

Plugin callbacks may run concurrently. Plugin-owned `user_data` and action
instances must therefore follow the concurrency guarantees documented by their
extension type. Exceptions must never cross the C boundary.

## Performance model

Registries are consulted while composing a pipeline, not for every high-level
query dispatch. A compiled plugin planner is one direct function-pointer call
plus its C value marshalling. Its shared-library lease is copied at compilation
and no plugin-host lock is held during execution.

Traversal costs, constraints and heuristics run inside node expansion and are
therefore hot-path callbacks. Use them for project-specific policy that cannot
be expressed with built-in data, keep them allocation-free, and benchmark them
with the same workloads as the final application.

Motion models are also direct hot-path callbacks because they run every
simulation tick. The host performs fixed-size value marshalling and validation,
but no allocation or registry lookup is required after the caller resolves a
model. Keep the callback allocation-free and benchmark it at the intended tick
rate and agent count.

## Trust boundary

A native plugin is executable code in the host process. The loader validates
contracts and outputs, but it is not a security sandbox. Applications must load
only trusted libraries from controlled locations and should verify their own
signatures or hashes before calling `NavigationPluginHost::load`.

The integration tests build five real shared libraries: a complete reference
plugin, incompatible and partially failing plugins, an actual legacy provider descriptor,
and a provider with conflicting capability declarations. They cover ABI rejection, rollback, every extension adapter,
cancellation, deadlines, active-action unload refusal and deferred library
release, all numeric query fields, snapshot changes and invalid writer output.

### Host planner handles

The main ABI 1.41 exposes retained Volume planner descriptors and their generational
registry in C and Java. The plugin and host entry points use the same planner
adapter and query/writer invocation. Callbacks read an immutable Volume snapshot;
source mutations during a callback cannot mix generations inside that view.
See [host planner ownership and limits](host_navigation_planners.md).

### Host query services

Plugin API 1.4 and main ABI 1.42 expose borrowed policy/observer invocation
services shared by provider and planner callbacks. Descriptor service declarations
are opt-in; absent declarations reject attached policies before execution. A
failed service call invalidates the entire result even if the callback ignores
its status. See the [service contract and limits](query_services.md).
