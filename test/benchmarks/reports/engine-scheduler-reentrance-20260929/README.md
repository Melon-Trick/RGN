# Engine scheduler ownership

The same five-case regression was compiled against the old scheduler and the corrected scheduler with their matching internal class/queue headers. Windows ARM64 LLVM-MinGW native-dev flags and the unchanged archive supplied other components. All five old cases deadlock and are stopped after three seconds; all five corrected cases pass.

Cases: cancellation of all jobs, cancellation preserving maintenance, cancellation under persistent allocation failure, request admission failures, detached admission failures. Host deleters inspect statistics, submit and cancel new work, and perform nested cancellation. Request readiness and atomic queue publication are checked before host release. Large callable captures ensure their ownership transfers instead of relying on a particular std::function small-object move implementation.

The common priority queue transfers selected owners into empty preadmitted storage, preserving survivor priority/FIFO; insufficient output capacity changes nothing. The old eraseIf entry point was removed after discovery found only this scheduler and its regression test. Full removal reuses takeAll. Insertion admits retirement storage on SharedBudgetAllocator using the existing reserveGeometrically helper. All charges, including spare retirement capacity, are retained and returned at scheduler destruction. No callback is run while the queue mutex is held; nested insertions admit their own retirement capacity.

The historical engine-scheduler-memory test keeps its ordering/cancellation/pressure/ownership oracles and now supplies retirement storage explicitly. Its standalone kernel portions passed against the corrected objects. Its NavigationEngine consumers require a coherent rebuild because NavigationEngine::Implementation embeds this scheduler by value; mixing the old archive layout is not a valid validation. A common development.py run is required before accepting that consumer scope.

Native source: native/tests/engine_scheduler_reentrance_tests.cpp; link native/tests/src/allocation_failure.cpp and include native/internal. CTest gives each case its own bounded process.
