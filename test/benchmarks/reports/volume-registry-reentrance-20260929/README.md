# Volume registry reentrance

The same regression source was compiled against the source before and after the correction, using the configured Windows ARM64 LLVM-MinGW native-dev toolchain. Other components came from the unchanged native archive. This isolated check is not a complete repository rebuild.

Five corrected cases pass: remove, clear, publish, retained, refused. The baseline blocks in remove/clear/publish and in the valid cleanup after an atomically refused removal. Each process has a two-second diagnostic timeout. The retained-owner case passes both versions: final release occurs later, outside a registry operation.

Callbacks verify published membership, then register/read/unregister a sentinel and check generation advancement. The correction retains the old immutable world until after the writer lock is released; no allocation, state transition or generation change was added. Deleters may reenter ordinary operations, but not an object whose lifetime is ending.

Regression source: `native/tests/volume_registry_reentrance_tests.cpp`. Detailed before/after process results are in `results.json`.
