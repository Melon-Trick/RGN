# Repository instructions — refoundation

Read [the requirements](cahier_des_charges.md), [the project status](README.md)
and [the current task](objectif.md) before work; consult [remaining work](remaining.md)
for the global backlog. The user's latest decisions
supersede all previous single-agent retirement and architecture mandates.

## Current authority

- RGN restarts from zero. The old Engine and Java bindings have been removed;
  do not restore disabled runtime implementations, old ABI stubs or competing paths.
  Keep the Studio and profiling materials that serve as reference inputs.
  The current products are described in the [C++ guide](docs/cpp/README.md)
  and the [Java guide](docs/java/README.md). Publish artifacts from matching sources.
- Design the new architecture, support and bindings WITH the user before coding
  a replacement kernel. No automatic reuse of the old five-contract framework,
  registries' implementation, ABI, module graph or support classes.
  The user approved [the C++/Gradle organisation](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/architecture.md) and
  authorized implementation. Apply it without repeatedly asking to proceed.
  The user subsequently delegated architecture decisions within the agreed
  product: document rationale, alternatives, limitations and at least three
  independent relevant sources, then implement without step-by-step approval.
  Ask only when missing product intent or a genuine scope change needs a user
  decision; architecture/API work alone is not a new approval gate.
  The user subsequently approved [the navigation contracts](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/navigation.md)
  (Recast-style Ground, sparse Volume, shared A*, host movement models, double
  coordinates, public configuration/quotas), asking for one unified product.
  Implement this agreement without requesting approval again; preserve shared
  geometry/resources/search/results rather than separate engines per domain.
- The user approved T13's sourced movement catalogue/profile recommendations
  R1–R4 in the navigation contracts and requested implementation. Apply typed atomic
  resolution, cost/permission separation, immutable versions with observed
  interruption, and bounded sharing through existing owners. Do not reopen
  these principles; catalogue implementation alone does not close profile work.
- The user approved T15 P01-P08, now documented with the
  [family audit](https://github.com/Melon-Trick/RGN/blob/c19ed2c01f8b546a606d94f6ecbe0331541d4b67/docs/kernel.md#incremental-family): stable revisable graphs, shared
  immutable change sets, bounded isolated sessions, LPA* first, exact scalar
  costs with transition-count tie breaking, and common physical preparation.
  Implement without reopening that agreement. Remesh without identity mapping
  requires explicit restart; do not silently reuse ordinal IDs or reset budgets.
  Recheck primary sources for implementation practices, as explicitly requested.
- The user approved T15 P09-P12: NavigationSession retains planning and at most
  one existing MovementExecution, composed by the common builder with owned
  inputs, distinct planning/current worlds and common/profile incremental quotas.
  Implement this agreement without another ownership review. Planning repair
  never replaces an engaged authority or silently renews its grant.
- Reuse the old test Studio's useful window, rendering, editing and inspection
  foundations for the new product. Port one working slice at a time; never
  reconnect its removed navigation/CBS runners merely to restore compilation.
- Product: multi-agent, host-supplied executable movements, common and per-profile
  configuration, selectable search/incremental search/smoothing/steering,
  low memory, very long distance, generic C++ and Java bindings.
  Minecraft is the first host experiment, not a dependency of the kernel.
- The user reaffirmed the high-level C++ builders and declarative composition
  boundary (requirements U19-U22): host-owned movement descriptions plus geometry,
  contact and physics queries, with advanced prediction extensions when needed.
  Do not add kernel behaviors/factories/registry keys named walk, jump, dash,
  flight or a host action; migrate those prototypes to host declarations over
  shared generic primitives. Correct this boundary before extending demos.
  Builders compose real services, never placeholders for missing algorithms.
  Preserve explicit Dijkstra/A*/LPA*/D* Lite/D* and 2D/2.5D/3D requirements;
  do not present the current A* or the two demos as the whole product.
  The brainstorm applies across slices. Trace each slice to its requirements;
  user reminders clarify that agreement rather than reopen its authorization.
  Check the agreed boundary before adding APIs or behaviors and correct drift
  in code and consumers instead of narrowing requirements to the prototype.
- The [original steering proposal](https://github.com/Melon-Trick/RGN/blob/6a492ecfc347a1b9636f717c672a273e97aa8b5d/docs/edgn/steering.txt)
  remains in Git history. Use the [coverage catalogue](tools/test/steering_coverage.csv)
  to distinguish implemented primitives, compositions and host intents.
- Keep FlameGraph and useful profiling/Studio/fixture inputs. Keep licences and
  provenance for retained derived sources. Do not modify test/integrations/foxglove.
- No production dependency on an external GitHub project, submodule or source
  download during build/runtime. Reviewed source may be integrated locally with
  revision, provenance, modification record and required licences/notices.
  Integrate retained navigation implementations into their owning feature's
  source package, not a kernel vendor tree. Keep upstream rights/provenance
  identifiable there; moving source never removes licence obligations.
  Closed-source development does not remove existing upstream rights. A future
  open-source release is undecided. Do not change repository visibility or remove
  existing licences; settle new-code licensing before its first implementation.
- Every design/algorithm choice needs at least three solid relevant sources,
  with alternatives and limitations. Prefer primary sources. Three pages of
  one work are not three independent sources. Record user requirements separately
  from technical proposals; do not turn a proposal into an approved architecture.

## Development rules still applicable

- Work alone, on main, unless explicitly instructed otherwise. Preserve unrelated
  edits. Inspect Git status first. Keep changes coherent, validated and small;
  commit and push completed units with classic conventional titles (docs, chore,
  feat, fix, perf, test, etc.), without mandatory issue prefixes.
- Use the pinned clang-format/style for owned C++: `python tools/format_cpp.py
  --write`, then `--check` (Gradle: formatCpp/checkCppFormat). Do not leave dense
  hand-compressed code. Never format retained upstreams, references or integrations.
- Follow the C++ naming convention enforced by `.clang-tidy`:
  PascalCase types; lowerCamelCase functions, variables, values;
  trailing `_` for private/protected instance state, including const members.
  Public data records use unsuffixed names; internal implementation state may
  retain the suffix when exposed to its local builder. Namespaces are lowercase
  snake_case except the existing public `*Algorithms` catalogues. Name interfaces
  by role, without an I prefix or Hungarian type encoding. Keep required standard/
  host names unchanged and never rename upstream declarations. Prefer descriptive
  names proportional to scope; mathematical notation and short local indices are
  valid. Use `tools/check_cpp_naming.py` with existing compilation databases;
  report unparsed files explicitly. Casing checks do not replace semantic review.
- Keep concrete algorithms in named .cpp files under their owning family, with
  registry/composition separate from their calculations. Share common kernels
  (e.g. best-first A*/Dijkstra, consistent LPA*/D* Lite); no files that merely
  alias factories, duplicated owner protocols or public header per preset.
  Concrete implementations MUST live in the family's `algorithms/` subdirectory,
  including steering modes, smoothing passes and search strategies. Keep shared
  implementation mechanisms in `detail/`, and registry/builder composition at the
  family root. A*/Dijkstra each own their ranking calculation in their .cpp;
  sharing best-first never exempts them from the requested file separation.
- No hard-coded behavioral settings. Public configuration owns speeds,
  tolerances, distances, weights, horizons and budgets. Defaults have one future
  owned source of truth; do not reuse the old schema as an implicit new decision.
  Mathematical identities and documented structural invariants are allowed.
- Keep cohesive responsibilities, explicit ownership and substitutable contracts.
  Consumers depend on contracts; composition selects implementations. SOLID does
  not require a class/interface/file for every helper or per-call event buses.
  Prefer standard mechanisms and shared kernels to custom frameworks.
  Check units, capabilities, errors, memory/work, concurrency and lifetimes when
  substituting implementations. Steering compositions reuse their primitives;
  smoothing and avoidance must preserve the physical movement contract.
  Support owns technical mechanisms, not navigation algorithms.
- Persisted keys belong to an owned format catalogue. Enums describe closed
  sets, not a universal catalogue of strings or extensible strategies.
- Keep runtime independent of Studio, profiling and host-specific adapters.
  Put new platform integration benches in `platform-test/<platform>/`.
  They consume built products and remain outside the core module source sets.
  Do not duplicate native algorithms in Java. Java package-qualified type names
  belong only in imports; nested types may use their imported owner. This does
  not restrict C++ namespace syntax.
- No fixture-specific fixes, hidden retries, fake success, implicit budget growth
  or weakened safety checks. State model assumptions and unsupported capabilities.
- Comment optimizations at implementation: input sizes, time and temporary/
  retained memory complexity, assumptions, guarantees and excluded costs.
  Retain comparable measured evidence for performance claims.
- Test only the changed component and its direct regressions. Use the current
  explicit scopes in tools/test/DEVELOPMENT.md. No full campaign by default.
  A targeted pass does not qualify an entire product. Work toward three to five
  meaningful categories per behavior lot, not duplicated assertions.
- Disk is a resource: reuse configured build trees, bound opted-in outputs,
  do not create reports/profiles/caches in runtime implicitly. Never erase user
  files, retained Git worktrees or unrelated build trees. Do not create an SDK
  copy on every retry. Verify canonical paths before recursive deletion.
  Opted-in writers need owned locations, size/retention limits and explicit
  disk-full failures.
  Do not accumulate raw validation archives or repeated SDK snapshots as proof.
  Keep only test executables needed by the active scope; retain reusable objects,
  libraries and local tools. Relink selected targets when needed, without
  recreating every retired test binary as a side effect of a Java-only change.
- Before removing an entry point, inspect builds, CI, scripts, documentation
  and tests. Remove obsolete registrations together; mark retained reference
  consumers explicitly. Do not leave launchers silently running stale binaries.
- Follow the Codex goal through objectif.md. Keep only the current task there,
  including its context and every decision, rationale, alternatives, sources,
  validation and next action. On completion, document the result and context
  in the relevant C++ and Java guide chapters before replacing the entire task
  block with the next task. Keep qualification commands in tools/test/DEVELOPMENT.md
  and the historical decisions in Git. Keep objectif.md free of completed-task entries.
  Keep remaining.md as the global backlog and cahier_des_charges.md as requirements.
  Do not recreate parallel ticket/debt/strategy/handoff documents. Check only
  evidenced work; old code deletion is not a solved algorithm.
- Communicate briefly in French. Continue authorized work without repeated
  architecture validation requests. Research and record decisions rigorously;
  ask only for missing product intent or changes to the agreed scope.
