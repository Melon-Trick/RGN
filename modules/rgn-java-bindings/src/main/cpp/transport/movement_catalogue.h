// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation_profile.h"

struct RgnMovementCatalogue {
    const std::thread::id owner{std::this_thread::get_id()};
    const rgn::MovementCatalogue value;
    RgnMovementCatalogueReport report;
};
namespace rgn_java {
RgnStatus access(const RgnMovementCatalogue*) noexcept;
RgnStatus readMovementDefinition(const RgnMovementDefinition&,
                                 rgn::MovementDefinitionOverride&) noexcept;
RgnStatus readMovementOverrideValue(const RgnMovementOverride&,
                                    uint64_t maximumKeyBytes,
                                    uint64_t maximumDurations,
                                    rgn::MovementOverride&,
                                    std::size_t& durations) noexcept;
}
