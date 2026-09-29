# Stable Engine callable ownership

The retained regression uses a small, nonthrowing-copy callable whose copy constructor
reads scheduler statistics. libc++ may clone such a callable when moving a
`std::function`. Thus a nothrow `Job` move alone did not prevent host code from running
under the scheduler mutex during heap insertion, ordering or removal.

Three cases (request, maintenance, worker execution) each block for the retained
three-second process limit before this correction. They pass afterwards, together
with all five existing scheduler ownership cases, including persistent allocation
failure and allocation sweeps. See [results](results.json).

Each callable now has stable shared ownership, allocated on the scheduler's existing
`SharedBudgetAllocator` before taking the queue mutex. The heap moves only owners.
There is one additional admitted allocation per accepted callable; queue entries are
smaller. This report makes no throughput or overall memory improvement claim.
Cancellation still transfers owners without allocating, publishes state first and
destroys captures outside locks. The shared queue documents that nothrow moves must
also avoid host callbacks; it does not infer that semantic property from a type trait.

The proof compiled the old scheduler with its matching retained header and the new
one with the current header, using native-dev flags and LLVM-MinGW ARM64. Other
dependencies came from the coherent shared archive. `clang-tidy` passed the modified
production unit. Shared development.py validation remains the coordinator's next step.
