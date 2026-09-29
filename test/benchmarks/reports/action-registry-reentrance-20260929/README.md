# Action registry reentrance

Baseline: `c54a1475` (HEAD before this correction), Windows ARM64, configured LLVM-MinGW native-dev toolchain. The isolated probe compiled both implementations and the same test with native public/private headers exported from that baseline; it linked the unchanged native archive for other components. This is source/header compatibility evidence, not a complete independent rebuild of HEAD.

Nine corrected cases pass. The baseline deadlocks in action/transition/provider removal, batch removal, factory copy and execution release. Each process was terminated after two seconds. Duplicate registrations pass on both implementations and are retained as characterization cases.

The retained `results.json` contains every process outcome. `native/tests/action_registry_reentrance_tests.cpp` is the regression source; CTest runs every case independently with a ten-second timeout. No timing-performance claim is made.

The correction publishes node removal under the mutex and releases host ownership afterwards. Factory capture is pinned by the existing active capacity while copying outside the mutex. It does not include the separate physical interruption ABI extension.

Official shared validation also passed all nine cases and action-lifecycle in `build/plan-team/cbs-and-actions/20260929-100238-9e37a2c0/tests.log`.
