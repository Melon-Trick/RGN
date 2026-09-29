# Plugin load rollback and host replacement

ARCH-001, 29 September 2026. Isolated Windows ARM64 probes use the configured
LLVM-MinGW toolchain and native-dev archive. Only the plugin host implementation
is replaced between versions; the same permanent test and DLL fixtures are used.
This is lifecycle/allocation evidence, not a navigation or timing benchmark.

The reference implementation is the version of `navigation_plugin_host.cpp`
from main `f44c5797`, retained in the staging reproduction directory. The reference
fixture registers a planner, cost, constraint, heuristic, provider, geometry,
action and motion model. Geometry is retained through plugin metadata; all seven
external registry contributions are checked, including the action without a
public registry count.

| Case | Before | After |
| --- | --- | --- |
| Self move, then replacement by an empty host | Six registry entries and the action remain | All removed |
| Reference fixture, 200 allocation ordinals | 48 injected failures, 17 orphaning cases | 48 failures, no orphan; retry succeeds |
| Legacy fixture, 200 allocation ordinals | 23 injected failures, 7 orphaning cases | 23 failures, no orphan; retry succeeds |
| Persistent refusal armed after provider publication | Five registry entries remain | No orphan; retry succeeds |

The unmodified plugin-host contract also passes with the corrected object,
including reentrant registry events and deferred library lifetime. Two changed
translation units pass clang-tidy with the repository checks. Each isolated
process is bounded by 30 seconds. The coherent native-dev CTest checkpoint
`20260929-112838-04ad1e2e` passes all four lifecycle modes and the existing
plugin-host contract (5/5). Its unrelated configuration guards initially failed;
those failures do not alter this lifecycle scope.

The correction reserves bookkeeping before registry publication, prepares the
map node before plugin callbacks, and rolls back every unpublished contribution
through RAII even if diagnostic/metadata allocation throws. The loading-ID lease
borrows the already retained ID; it cannot fail to construct after insertion.
Move assignment runs the replaced host's cleanup. No public mode or ABI changes.

Registry visibility during plugin initialization is unchanged: rollback is not
isolation. Consumers must not start plugin actions before successful loading,
and must stop active plugin actions before destroying/replacing the host.
Allocation failures may still propagate from the C++ load API after rollback.

Reproduction: `build/plan-team/architecture-review/plugin-lifecycle/proof.py`
freezes the before implementation, compiles both objects against the same native
archive, runs the permanent `plugin_lifecycle_tests.cpp` and the old plugin-host
contract. The permanent CTest modes are `move`, `sweep`, `persistent`, plus a
legacy-fixture sweep. Machine-readable failures and passes are in
[results.json](results.json).
