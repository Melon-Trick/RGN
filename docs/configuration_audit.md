# Configuration audit

Audit date: 2026-09-03.

## Outcome

The configuration kernel centralizes 115 values: 76 behavioral settings, 35 soft resource limits
and four hard resource limits. They cover the complete path-query policy, Ground rasterization and
traversal generation, SVO construction/partitioning/query budgets, high-level Engine presets,
generic agents, movement control, scheduling, automatic provider transitions and diagnostics.

These values now originate in `config/navigation.schema.json` and feed C, C++, Java and generated
documentation. The native ABI 1.14 and Java SDK expose the previously hidden path, Ground, SVO and
movement-progress policy. Minecraft exposes its expanded-node budget in the settings file and records it in replay
schema 2 while continuing to read schema 1 reports.

This is a completed vertical migration, not a claim that every numeric literal in the repository is
configuration. A conservative member-initializer scan still finds 96 direct numeric policy-looking
initializers across 24 public navigation headers. The CI baseline also records nested and
multi-value initializers. Some are genuine remaining product defaults; others are value-type
defaults, protocol constants or algorithm invariants and must not be moved blindly.

## Remaining migration groups

| Priority | Area | Decision |
|---:|---|---|
| 1 | Volume/archive/streaming allocation limits | Add to the schema and expose cohesive storage profiles |
| 1 | Surface, spatial-query and multi-domain budgets | Add to the schema and complete their C ABI tails |
| 2 | Avoidance, context steering and motion models | Define agent/vehicle profiles instead of sharing unrelated defaults |
| 2 | Navigator, replanning, following and trajectory | Define execution and recovery profiles |
| 3 | Tactical analysis and kinematic-link generation | Define offline-analysis profiles |
| Review | Shape constructors, enum values, format markers and numerical epsilons | Keep local when they are correctness or wire-format invariants |

## Native warning debt

First-party targets are strict under LLVM 22 and warnings are errors. The integrated Ground build
and query numerical kernels are deliberately still on an advisory migration lane. A Release build
shows a large historical set of sign and width conversion warnings there. This is bounded to the
private Ground kernel and does not suppress compiler errors, but it remains explicit technical debt:
the advisory exception must be removed module by module after integer-domain tests are added.

## Enforced now

- deterministic generated-output verification in CTest;
- reviewed `config/numeric-defaults-baseline.json` drift detection, so new public numeric policy
  defaults cannot enter unnoticed;
- append-only ABI layout checks, including the frozen ABI 1.7 prefix;
- strict C/C++ formatting and LLVM 22 analysis for first-party modules;
- strict Java formatting, Javadoc and API-contract checks;
- Minecraft module boundaries, formatting and tests;
- 15 Release benchmark contracts;
- required third-party provenance retained in one centralized notice area.

The next configuration batch should reduce the recorded 89 candidates and update this audit. It
must not introduce a global mutable configuration service or move algorithmic invariants merely to
make the count reach zero.
