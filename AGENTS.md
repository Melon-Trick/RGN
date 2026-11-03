# Repository instructions — refoundation

Read [the requirements](cahier_des_charges.md), [the handoff](docs/HANDOFF.md)
and the active tracking documents before work. The user's latest decisions
supersede all previous single-agent retirement and architecture mandates.

## Current authority

- Start RGN again from zero. Remove the old Engine and Java bindings now;
  do not keep disabled runtime implementations, old ABI stubs or competing paths.
  Studio and profiling materials may be retained explicitly as reference inputs.
  This is not a working SDK release. Do not publish old artifacts as the new product.
- Design the new architecture, support and bindings WITH the user before coding
  a replacement kernel. No automatic reuse of the old five-contract framework,
  registries' implementation, ABI, module graph or support classes.
- Product: multi-agent, host-supplied executable movements, common and per-profile
  configuration, selectable search/incremental search/smoothing/steering,
  low memory, very long distance, generic C++ with future Java bindings.
  Minecraft is the first host experiment, not a dependency of the kernel.
- Preserve docs/edgn/steering.txt exactly as user-owned material; do not stage
  or modify their current edit. Read its proposals critically: it is not code
  already implemented, and compositions are not all independent algorithms.
- Keep FlameGraph and useful profiling/Studio/fixture inputs. Keep licences and
  provenance for retained derived sources. Do not modify test/integrations/foxglove.
- Every design/algorithm choice needs at least three solid relevant sources,
  with alternatives and limitations. Prefer primary sources. Three pages of
  one work are not three independent sources. Record user requirements separately
  from technical proposals; do not turn a proposal into an approved architecture.

## Development rules still applicable

- Work alone, on main, unless explicitly instructed otherwise. Preserve unrelated
  edits. Inspect Git status first. Keep changes coherent, validated and small;
  commit and push completed units with classic conventional titles (docs, chore,
  feat, fix, perf, test, etc.), without mandatory issue prefixes.
- No hard-coded behavioral settings. Public configuration owns speeds,
  tolerances, distances, weights, horizons and budgets. Defaults have one future
  owned source of truth; do not reuse the old schema as an implicit new decision.
  Mathematical identities and documented structural invariants are allowed.
- Keep cohesive responsibilities, explicit ownership and substitutable contracts.
  Consumers depend on contracts; composition selects implementations. SOLID does
  not require a class/interface/file for every helper or per-call event buses.
  Prefer standard mechanisms and shared kernels to custom frameworks.
- Keep runtime independent of Studio, profiling and host-specific adapters.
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
- Before removing an entry point, inspect builds, CI, scripts, documentation
  and tests. Remove obsolete registrations together; mark retained reference
  consumers explicitly. Do not leave launchers silently running stale binaries.
- Keep tickets.md, remaining.md, debt.md and strat.md concise and current;
  check only evidenced work. Old code deletion is not a solved old algorithm.
  Remove closed tickets rather than maintaining a closed-ticket archive.
- Communicate briefly in French. Continue authorized work without repeated
  permission questions. Ask substantive architecture questions as part of the
  current collaborative design, without implementing unapproved answers.
