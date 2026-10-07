#pragma once

/// @file
/// Compatibility include for the framework's retained-memory budget and leases.
/// Admission, byte accounting and release belong to the shared ledger contract;
/// this navigation path adds no second pool or reclamation behavior.
#include <rgn/framework/memory/retained_memory_budget.h> // IWYU pragma: export
