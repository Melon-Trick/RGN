#pragma once

// Synchronous entries owned by the domain-contract driver; failed checks throw.
// Keep their declarations shared with the defining units, without importing algorithms.
void verifyCbsPairCostSupport();

namespace cbs_test {
void budgetContracts();
} // namespace cbs_test
