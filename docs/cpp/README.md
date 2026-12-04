# RGN C++ user guide

The native kernel provides builders, planning and execution owners, and extensible strategies. Build against the installed `include/rgn/` headers and the `RGN::Kernel` CMake target.

| Responsibility | Guide |
| --- | --- |
| Install RGN and create a first plan | [Getting started](getting-started/README.md) |
| Define geometry, bodies and movement | [World and movement models](world/README.md) |
| Set up the DSL, choose a search and handle changes | [Profiles and planning](navigation/README.md) |
| Smooth paths, steer and move a body | [Control and execution](control/README.md), [built-in modes](control/modes.md) and [126 steering recipes](control/recipes.md) |
| Manage other agents and large worlds | [Coordination and streaming](coordination/README.md) |
| Organize decisions and actions | [Missions and Robot](missions/README.md) |
| Find an API or diagnose a failure | [C++ reference](reference/README.md) |

## Request lifecycle

1. Give the host world a frame, units, a revision and a body ID.
2. Prepare a Ground, Volume, mixed or declared source and choose the allowed movement keys in a profile.
3. Configure the search with `NavigationProfileBuilder`. Open a plan with `NavigationBuilder` or use a shared `NavigationContext`.
4. Advance in slices, inspect the prepared phases and run any configured smoothing passes.
5. Admit the movement and update its authority with actual host observations and receipts.
6. Repair, stop or replan when the observed state requires it.

The [Java guide](../java/README.md) describes the same model through JNI.
