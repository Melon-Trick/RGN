# BeyondTheStars Native SDK reference

BeyondTheStars is an engine-neutral C++20 navigation, trajectory, avoidance and movement SDK. The
installed surface has three deliberate entry points:

- `beyond_the_stars/beyond_the_stars.h` exposes the stable, lightweight C++ query API;
- `beyond_the_stars/navigation/navigation.h` exposes the complete modular C++ runtime;
- `beyond_the_stars/native_api.h` and `plugin_api.h` expose versioned C ABIs for bindings and native
  plugins.

For complete runtime integration, start with `NavigationService` from the modular runtime header.
It is the owning product facade over providers, multi-domain routing, agent profiles, movement
controllers, semantic actions and diagnostics. The lower-level planners, registries and controllers
remain public for specialized integrations, but applications do not need to assemble them individually.

## Contract conventions

Values passed by reference or pointer are borrowed for the duration of a call unless the declaration
explicitly says they are retained. `std::shared_ptr` parameters transfer shared lifetime, while raw
service pointers are non-owning and must outlive their consumer. Result objects own their storage.

Immutable `Volume`, `NavigationSnapshot`, compiled pipeline and policy objects may be queried
concurrently. Stateful controllers and navigators are single-owner unless their type documentation
explicitly promises synchronization. Registry and publication services serialize mutation and return
retained immutable state to readers.

All public query paths are bounded by caller-visible budgets. A budget failure is distinct from an
unreachable destination and never publishes a partial world mutation. Asynchronous cancellation is
cooperative and checked at documented planner checkpoints.

## Extension model

Prefer typed C++ interfaces and registries for statically linked integrations. Use the plugin C ABI
when extensions are loaded dynamically or built by a different toolchain. Identifiers are generic and
application-defined: custom movement, traversal and semantic behavior does not require editing a
central enum.

## Building this reference

Configure with `BEYONDTHESTARS_BUILD_DOCUMENTATION=ON`, then build the
`beyond-the-stars-docs` target. Generated HTML is written below the build directory in
`documentation/html`; XML for downstream SDK tooling is written in `documentation/xml`.

The documentation target first rejects any installed header with no structured documentation, then
runs Doxygen with malformed commands and unresolved documentation links treated as errors.
