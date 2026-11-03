# Repository instructions

Follow the ticket, commit-title and evidence conventions in [convention.md](convention.md).
Java package-qualified type names belong only in imports; use simple names in
signatures, method bodies, annotations and Javadoc. Keep package/module syntax
and nested types through their imported owner; this rule does not change C++ namespaces.
For tracked work, prefix new commits with the existing issue ID, for example
`[STREAM-001] fix: preserve action endpoints`. Use one type per commit.
Update `tickets.md`, `remaining.md`, `debt.md` and `strat.md` as applicable; check only work
whose scope is supported by retained validation evidence.
Remove closed tickets from `tickets.md` and `debt.md` in the closing commit;
do not maintain a separate closed-ticket archive. Preserve useful regression tests.

## Working agreement

- Current product scope (3 November, explicit user decision): V1 navigates one
  agent. Remove CBS/MAPF, reservations, formations, traffic, crowds, collective
  preparation/publication and their C/C++/Java/Studio consumers, controls, schemas,
  tools and obsolete tests. Do not retain disabled implementations or public stubs
  for V2. This supersedes the previous multi-agent delivery order and CBS closure
  criteria. Retired requirements are withdrawn, never reported as solved.
  Keep precise individual navigation, world/source validity, typed refusals,
  explicit budgets, atomic admission and host acknowledgement. Preserve reusable
  contracts and mechanisms only where individual consumers still use them.
  Cardinality belongs to runtime admission/composition, not search or geometry
  algorithms. Future V2 coordination must compose these services independently;
  do not implement it or add speculative extension scaffolding during this removal.
  See [the V1 scope](docs/v1_single_agent.md). Finish the removal across products
  before claiming that V1 is single-agent; admission guards alone are insufficient.
- Hard-coded behavioral settings are forbidden. Users choose speeds, tolerances,
  distances, weights, horizons and budgets through the owning public configuration;
  omitted values use defaults from `config/navigation.schema.json` and its generated
  C++/C/Java constants, never copied literals or hidden overrides in consumers.
  Mathematical identities and structural/ABI invariants are allowed; non-obvious
  technical constants must be named and justified by their contracts. Fixture
  literals remain in tests. Do not enlarge the numeric
  default baseline to admit new handwritten settings. See `CODE_REVIEW.md`.
- The permanent architecture mandate in [CODE_REVIEW.md](CODE_REVIEW.md) is mandatory
  for every future change and agent. Every behavior implementation must satisfy an
  explicit interface contract; consumers depend on contracts, composition selects
  implementations. Static and dynamic interfaces are both valid when substitutability,
  ownership and performance are verified. Keep SRP, cohesive feature subpackages,
  shared kernel/runtime services and domain helpers; prevent semantic duplication.
  This applies to every feature regardless of domain: define interchangeable
  implementations and typed commands/state-transition events at its boundary.
  Composition owns wiring; events report facts under explicit ordering, lifetime,
  failure, reentrancy and budget contracts. Do not hide authority in a global bus.
  Value types/pure helpers retain data/calculation contracts; their owning feature
  carries lifecycle events, without mandatory virtual hierarchies or per-call events.
  Before integrating an agent's work, review and repair its architecture, then extend
  the review across the project. Passing tests alone does not establish architectural
  compliance. Record remaining findings under ARCH-001 and the owning feature ticket.
- SOLID is mandatory across owned C++, C transport, Java, Studio and tooling;
  apply [the concrete SOLID review](CODE_REVIEW.md#solid-obligatoire).
  Require cohesive responsibility, extension through owned contracts, behavioral
  substitutability, consumer-sized interfaces and dependency inversion at composition.
  Check ownership, failure, capabilities and work budgets when substituting implementations.
  This does not require virtual classes everywhere or one interface/file per helper;
  reuse existing owners and remove replaced paths after validation. Review violations
  in changed code before integration; track inherited findings under ARCH-001 and the
  owning ticket. Generated code is subject to the same boundary contracts.
- Composition mandate (22 October): apply the five semantic contracts **Intent,
  Candidate, Certificate, Admission, ExecutionAuthority** from
  [CODE_REVIEW.md](CODE_REVIEW.md#composition-par-cinq-contrats) and the
  [global pipeline](docs/sdk_development.md#pipeline-globale-de-navigation-multi-agent).
  Map them to existing owners before changing behavior; do not create a parallel
  Engine or require five new public types. Multi-agent orchestration composes
  individual services; CBS is a coordination strategy behind its contract.
  Candidates never mutate published state. Certificates state checked properties,
  assumptions, source/observation validity and relevant temporal/quality limits.
  Admission revalidates and publishes atomically. Exactly one execution authority
  advances each body; transfer authority only after successful publication.
  Observe first, then continue, replan when necessary and authorized, or stop under
  the physical contract. Never turn a refusal into an implicit retry, grant renewal
  or instantaneous stop. Migrate one vertical feature slice at a time, reuse its
  shared contracts and remove the replaced competing path after validation.
  Keep one attempt context with cumulative work credits, source/observation
  provenance and explicit quota scopes; releasing memory does not refund work.
  Preserve typed refusal causes and the host application/acknowledgement boundary;
  internal atomic publication is not an external physics transaction. Defer new
  features, modes, public behavior and algorithm optimizations during the current
  architecture-first restructuring; preserve behavior while extracting shared owners.
  Require complete individual/dense/perturbed journeys before claiming generalized
  composition. Add CoordinationEpisode only for a demonstrated ownership gap;
  keep it synchronous and free of navigation algorithms. Derive executable composed
  capability checks from native contracts, never copied consumer allowlists.
- Work on `main` unless the user asks otherwise. Inspect the working tree first and preserve
  unrelated edits. Commit completed, validated changes; push when requested.
  Integrate completed work into `main` before pushing; detached validation references are not
  feature branches to merge.
- Commit each coherent, validated unit promptly instead of waiting for a whole large
  workstream. Keep commits small and independently buildable; include the relevant test
  and evidence, and separate unrelated fixes, feature work and architectural extractions.
  The coordinator alone stages, commits and pushes when agents share the checkout.
- Comment each optimization in detail at its implementation: define the input sizes,
  time and auxiliary/retained memory complexity (for example O(1) or O(n)), assumptions,
  preserved guarantees and excluded callback/allocation/reclamation costs. Distinguish
  asymptotic improvements from smaller constants; link measured gains in the evidence.
- Read `tickets.md`, then the relevant sections of `remaining.md`, `debt.md` and `strat.md`
  before continuing tracked work. Keep the next concrete action and remaining limitations current.
- For a handoff, start with [docs/HANDOFF.md](docs/HANDOFF.md). Update existing
  status entries rather than appending chronological checkpoints; keep dated
  evidence in its report and historical states in Git. Do not present old scan
  counts or targeted passes as a current global qualification.
- Communicate briefly in French. Continue authorized work without repeatedly asking to proceed.
- Work with a single agent. Do not restart delegation or parallel agents unless the user
  explicitly asks again. Prefer small, validated commits and bounded validation scopes.
- Current priority: perform the V1 single-agent retirement alone, in coherent
  validated commits. Preserve individual semantics, budgets, C++/C/Java/Studio
  parity and useful individual regressions. Do not resume congestion, CBS or crowd
  optimization campaigns. Prior CBS qualification is historical, not V1 scope.
  ARCH-001 remains open until the removal and individual contracts are evidenced.
- Use [docs/frameworks.md](docs/frameworks.md) to find shared services and their
  owning helpers. Keep that map current when moving a framework. C transport code
  belongs to the feature subpackages documented in [modules/rgn-engine/src/ffi/readme.md](modules/rgn-engine/src/ffi/readme.md);
  shared transport mechanisms belong to `ffi/framework`, never native algorithms.
- The repository Gradle root composes the Engine, Java and Studio products; follow
  [docs/gradle_build.md](docs/gradle_build.md). CMake owns the native source graph,
  incremental objects and standalone SDK. Reuse the shared native adapter/lease,
  explicit component scopes and configured tools. Never recreate an independent
  leaf Gradle build or let root clean erase the parent `build/`. Qualify source
  relocation separately from the facade; keep feature packages inside their owners.
- When the user authorizes a multi-agent team, follow [docs/team_workflow.md](docs/team_workflow.md).
  Assign file ownership and centralize shared ABI changes, build scheduling and Git integration.
- Keep native C++ generic across host worlds. Maintain the host-neutral Java bindings,
  their ABI contracts, tests and publication independently of any application integration.
- Do not modify `test/integrations/foxglove`.
- Apply the same extensibility rule across all features: separate shared contracts and
  orchestration from algorithms or domain adapters. Reuse explicit interface contracts
  for every behavior implementation; do not force incompatible domain semantics together. Expose
  supported public modes and configuration through C++, C ABI and Java, with explicit
  unsupported-capability results and shared behavioral tests. Audit editor controls,
  persistence, reports and rendering as consumers too. Track unverified parity under
  ARCH-001; see [docs/extensibility_audit.md](docs/extensibility_audit.md).
- Design selectable algorithm/behavior families for large future catalogs. Keep each
  mode/policy implementation in its own source file in the owning feature subpackage,
  behind an explicit shared contract and separate from dispatch. This permanent rule
  applies to all families, including search, incremental routing, smoothing, edge cutting,
  steering, avoidance and compute backends. Share validation, budgets, objectives and
  common primitives. Prefer an immutable keyed dispatch table for built-in stateless
  strategies; keep existing retained registries/callback contracts for host extensions.
  Do not copy algorithms into Java. Guard native registrations and C/Java identities when
  adding a mode. State transitions and ABI conversions are not automatically separate
  algorithms; see [docs/algorithm_strategies.md](docs/algorithm_strategies.md).
  Adding a mode must not require algorithm-specific branches across consumers: register
  the implementation centrally, update public identities/builders and consumer options
  where exposed, and run shared contracts plus mode-specific regressions. Keep common
  algorithm kernels shared; do not duplicate them merely to create one file per mode.

## Validation

- Fix shared causes, never fixture identities: no scene names, coordinates, agent counts,
  input orders or report-specific exceptions in production behavior. Derive decisions from
  the public configuration, geometry, observed state and capability contracts. Keep a
  regression for the original failure, then vary relevant axes (scale, transform, ordering,
  body/dynamics, topology and domain) and replay historical consumers. A finite campaign
  does not establish universal progress: state feasibility assumptions, unsupported cases
  and budget limits. Apply this review to existing algorithms when extending or fixing them.
- For edit/build/test feedback, use `tools/test/development.py` and its documented scopes
  in `tools/test/DEVELOPMENT.md`. Reuse configured build trees and Gradle's `nativeTest`
  instead of compiling Java again with the standalone runner after a Gradle check.
  After restoring validation sources, verify executable provenance against those inputs.
  Preserved old timestamps can leave stale objects despite a green test/no-work build;
  invalidate only affected inputs when needed and retain the actual rebuild evidence.
  Follow [docs/storage_lifecycle.md](docs/storage_lifecycle.md); never replace the SDK/tree
  merely to repair that invalidation.
  User priority (26 October): test only the component being changed and its direct regressions.
  Select explicit scopes; do not use `auto`/`full` or launch unrelated native, Java, Studio or
  benchmark campaigns merely because a shared library was rebuilt. A targeted pass covers
  only its listed tests and cannot qualify the whole project.
  For component-level Python feedback, repeat `--python-test test_owner.py` with
  an explicit Python-enabled scope. `--scope tools` alone still selects the full
  Python suite; see `tools/test/DEVELOPMENT.md` for exact-file selection.
- Match validation to the change. For navigation behavior or performance changes, replay the
  affected contracts and relevant external Recast cases, including edited worlds and both
  route directions when those paths are affected.
  Add a focused regression that fails before the fix. Synthetic fixtures supplement external cases.
- Use the regression framework documented in `tools/test/NATIVE_REGRESSION.md` for changes that
  affect benchmark behavior or performance. Preserve reference builds and recorded failures.
  Investigate changed routes, resource metrics and timing failures; do not relax thresholds or
  delete old tests merely to make a change pass. A timing result marked inconclusive is not a pass.
- Generate visual evidence from native test outputs with `tools/visualization`. Inspect the images.
  Keep labels brief, explain the legend, use consistent axis scaling and show measured metrics
  when requested. Configuration labels must describe the actual run.
- WSL Ubuntu is available for dependencies and native tests; the user has no Windows administrator
  access. Write live WSL reports under Linux `/tmp`, then copy completed artifacts into the workspace
  to avoid Windows/WSL file-lock conflicts during atomic report replacement.

## Tools and local copies

- Disk space is a resource contract; follow [docs/storage_lifecycle.md](docs/storage_lifecycle.md).
  Reuse configured build trees after failures. Never make a fresh SDK/source copy per retry.
  Before reconfiguring an existing tree, reuse its cached CMAKE_COMMAND and
  CMAKE_MAKE_PROGRAM unless a toolchain migration is required and validated.
  Changing generator versions or compiler path spelling can invalidate unchanged objects.
  Before a large campaign, measure its output footprint and available space, and select
  an explicit scratch owner and retention policy. Keep the current comparison reference
  and original failure evidence; after verification/archive, remove superseded generated
  binaries, duplicate SDKs, raw profile copies and temporary extraction directories.
  Check storage at each completed unit, including WSL scratch. Runtime navigation must
  not implicitly create reports, profiles, build trees or persistent caches. Any opted-in
  persistent writer needs a user-owned location, configurable retention/size bounds and
  explicit disk-full behavior; it must never erase unrelated application/user files.
- Before retiring an entry point, check CMake, CI, scripts, imports, documentation and tests found
  through discovery. A filename with no direct reference is not sufficient evidence of disuse.
  Document retained optional tools and remove stale references alongside a confirmed removal.
- `modules/rgn-engine/tools` still contains the CMake/CI soak simulator; it is not deprecated by its location.
- Reference worktrees under `build/` are validation inputs. Do not register them as additional IDE
  VCS roots: doing so displays the same Git history twice. Their detached HEAD can be intentional.
  Nested tool clones also stay outside the IDE VCS roots; show only the main repository there.
  After creating a reference worktree and before committing, run
  `python tools/lint/check_ide_vcs.py`; repair unexpected mappings with `--fix`.
  This changes local IDE settings only; keep the detached validation references intact.
- Before a WSL campaign, verify `git -C <reference> rev-parse HEAD` there. A Windows-created
  worktree may need a relative `.git` link; preserve compatibility with the installed Git versions
  and do not upgrade the common repository format merely to repair that link.
- Keep vendored dependencies and generated outputs distinct from owned source when auditing
  duplication, lint or storage. Check applicable local instructions before editing a subtree.
