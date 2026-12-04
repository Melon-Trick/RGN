# RGN Java user guide

RGN Java exposes the C++ kernel through JNI. Fluent builders, records and callback interfaces make up the public API. A single JAR can contain native images for several platforms.

| Responsibility | Guide |
| --- | --- |
| Install RGN and create a first plan | [Getting started](getting-started/README.md) |
| Define geometry, bodies and movement | [World and movement models](world/README.md) |
| Set up the DSL, choose a search and handle changes | [Profiles and planning](navigation/README.md) |
| Smooth paths, steer and move a body | [Control and execution](control/README.md), [built-in modes](control/modes.md) and [126 steering recipes](control/recipes.md) |
| Manage other agents and large worlds | [Coordination and streaming](coordination/README.md) |
| Organize decisions and actions | [Missions and Robot](missions/README.md) |
| Find an API or diagnose a failure | [Java reference](reference/README.md) |

## Where to start

Use `GroundProfile.profile()` and `GroundNavigation.agent(…)` for a single Ground agent. Use `NavigationProfile.profile(…)` and `NavigationContext` for shared geometry, profiles and strategy registries. A request produces a plan or session. Your host applies its commands and reports the effects it actually observes.

See the [C++ guide](../cpp/README.md) for the underlying native contract.
