// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include <rgn/planning/incremental_search.h>
namespace rgn_java::incremental_wire {
RgnStatus shareRegistry(const RgnIncrementalRegistry*,
                        std::shared_ptr<const rgn::IncrementalSearchRegistry>&) noexcept;
void writeReport(const rgn::IncrementalSearchReport&, RgnIncrementalReport&) noexcept;
}
