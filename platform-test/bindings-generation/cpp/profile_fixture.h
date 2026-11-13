// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "profile_probe.h"
namespace rgn_probe {
// Host test input only. Not kernel defaults or a proposed SDK configuration factory.
rgn::NavigationConfigurationInput profileFixtureInput(rgn::NavigationCaptureLimits,
                                                      rgn::NavigationOverridePolicy,
                                                      rgn::WorkBudget&,
                                                      std::pmr::memory_resource&);
rgn::SearchReport profileFixtureSearch(const rgn::NavigationProfile&,
                                       std::uint64_t work,
                                       std::size_t scratchBytes,
                                       std::uint64_t maximumExpansions);
}
