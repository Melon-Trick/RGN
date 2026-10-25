#pragma once

namespace rgn_test {
/// Runs scalar/retained pressure checks synchronously on the calling thread.
/// Requires a supported floating environment; restores its saved rounding mode
/// on return or unwinding. Floating status flags have no restoration contract.
/// Throws when a checked numerical contract fails; no navigation publication.
void spatialPressureContracts();
} // namespace rgn_test
