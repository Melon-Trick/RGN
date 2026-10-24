# Configuration architecture

RGN separates configuration from algorithmic invariants. The objective is a stable,
typed contract across C++, the C ABI, Java and platform integrations without introducing global
string lookups into navigation hot paths.

The [Engine callback API](navigation_engine.md#configure-in-one-call) provides fluent overrides
without a terminal builder method. Setup objects hold temporary values; the existing typed
settings/records and Engine operations remain the validation/publication boundary. Their defaults
come from those existing records, and they add no C ABI layout or navigation algorithm.

## Source of truth

`config/navigation.schema.json` is the canonical catalog of product settings and resource budgets.
`tools/config/generate_navigation_config.py` validates it and generates:

- C constants used by ABI initialization macros;
- C++ typed constants used by domain settings records;
- Java constants used by immutable SDK records;
- `docs/configuration_reference.md` for operators and integrators.

Generated files are committed so consumers do not need Python. CTest verifies that they match the
schema. Generation is deterministic and `--check` never modifies the checkout.

Catalog ranges use inclusive `minimum`/`maximum`, or a finite numeric
`exclusiveMaximum` when the upper endpoint is open. The two upper-bound forms
are mutually exclusive; the generator requires a finite numeric default strictly below an open endpoint.
This describes metadata exactly without changing generated numeric defaults.
The generated Ground CSV is test-only: Java replays its polygon capacities
against the native SDK and preserves typed capability refusals. Runtime mesh
capacity remains native-owned; Java does not duplicate its capability allowlist.
The two-point route minimum is a representation invariant for start and goal,
not a user-budget default. Generation and its contract tests are checked in CI.

Hard-coded behavioral settings are forbidden by [CODE_REVIEW.md](../CODE_REVIEW.md).
The caller chooses public settings; schema defaults are fallbacks for omitted values.
Consumers preserve those choices instead of restoring defaults. Mathematical and
structural constants require a contract; a recorded numeric baseline is migration
debt, not permission to introduce new handwritten settings.

## Ownership model

Configuration moves through four stages:

1. The schema defines names, types, units, ranges, defaults and whether a value is a setting, soft
   limit or hard limit.
2. A host or product profile selects overrides while loading its own configuration file.
3. Domain records such as `QueryOptions`, `GroundBuildSettings` and `AgentProfile` validate and own
   immutable typed values.
4. Algorithms receive those records explicitly. They do not query a global registry, environment
   variable or string map while running.

This keeps policy at composition boundaries and mechanism inside the kernel. The C ABI stays
append-only: new fields are read only when `struct_size` reaches them, so older clients retain their
previous defaults.

## What belongs in the schema

| Category | Location | Reason |
|---|---|---|
| Search strategy, resolution, agent dimensions | Schema | Product behavior selected by an integrator |
| Time, memory, node, triangle and link budgets | Schema | Operational limits that need workload tuning |
| Diagnostics reservoir sizes and scheduler capacities | Schema | Observability and deployment policy |
| Mathematical constants and numerical epsilons derived from an algorithm | Source code | Changing them alters correctness assumptions |
| Enum wire values, ABI sentinels and serialization markers | Protocol declarations | They define compatibility rather than tuning |
| Tiny local loop widths proven by a data structure | Source code with a named constant | They are implementation invariants |
| Test fixtures and benchmark sample sizes | Test or benchmark configuration | They do not affect production behavior |

No mutable process-wide configuration singleton is permitted in the native kernel. Dynamic reload,
when a host needs it, builds a new validated settings snapshot and swaps it only at an owning service
boundary.

Allocator services are execution context, not serializable product settings. World projection
accepts a borrowed `std::pmr::memory_resource` (null selects the standard default resource).
Planning supplies its existing shared-budget resource; standalone C++ callers may provide another
resource without depending on private kernel headers. The resource must outlive the call and
support the caller's concurrency. Allocation failures propagate from raw World queries; Planning
converts its own quota exception into `budgetExceeded`, without disguising system allocation
failures as a geometric `noPath`. The C/Java Engine uses its existing retained-byte budget;
allocator pointers are never serialized or transferred through the C ABI. This covers projection
scratch, not clearance caches, returned batches, or all live process memory.

## Compatibility policy

- Schema keys are stable identifiers and are not silently reused.
- Defaults may evolve only with tests and a documented behavior reason.
- Removing a public field requires a major ABI revision.
- Adding an ABI field increments the minor version and preserves the old prefix layout.
- Platform report formats accept their supported older schema revisions and always write the newest.
- Generated outputs must be current before formatting, compiling or publishing.

This design follows the same broad principles as typed options/configuration systems used in large
applications: bind external values at the boundary, validate once, expose cohesive domain options,
and inject them into services rather than reading ambient mutable state.
