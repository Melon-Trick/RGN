#pragma once

/// @file
/// Compatibility include for the framework's SharedBudgetAllocator and containers.
/// Allocator copies retain the shared atomic ledger, including after Engine teardown.
/// Rebinding/allocation charging follow the owning contract; no navigation pool is added.
#include <rgn/framework/memory/shared_budget_allocator.h> // IWYU pragma: export
