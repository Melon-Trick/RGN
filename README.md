# RGN

RGN is a navigation, physical movement and mission framework for host applications. It connects geometry, search, smoothing, steering, local avoidance, coordination and observed execution. The host defines bodies, available actions and physics, then applies the resulting movement commands.

| Language | User guide | First program |
| --- | --- | --- |
| C++20 | [C++ documentation](docs/cpp/README.md) | [Build and open a plan](docs/cpp/getting-started/README.md) |
| Java 25 | [Java documentation](docs/java/README.md) | [Install and open a Ground plan](docs/java/getting-started/README.md) |

Start with one profile, one body and a validated plan. Add observed movement first, then world changes, coordination or missions as your application needs them.

## Development

- [Repository guidelines](AGENTS.md), [requirements](cahier_des_charges.md) and [backlog](remaining.md)
- [Validation](tools/test/DEVELOPMENT.md) and [profiling](tools/profiling/README.md)
- [Licenses and provenance](third_party.md)
