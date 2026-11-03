// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/support/work_budget.h>
#include <memory_resource>

namespace rgn {
// Borrowed synchronous operation context. Callback-local scratch must not
// escape; the operation owner reclaims its resource. Input/retained source
// storage is separately owned/bounded. Credits remain cumulative across features.
struct WorkContext {
    WorkBudget& work;
    std::pmr::memory_resource& memory;
};
} // namespace rgn
