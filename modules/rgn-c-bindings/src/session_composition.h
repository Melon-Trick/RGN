// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "session.h"
#include <rgn/navigation/source_composition.h>
#include <vector>

namespace rgn_c {
class CompositionInput {
public:
    [[nodiscard]] static bool readable(const RgnSessionCompositionSetup&) noexcept;
    [[nodiscard]] static bool charge(const RgnSessionCompositionSetup&, rgn::WorkBudget&) noexcept;

    CompositionInput(const RgnSessionCompositionSetup&,
                     std::shared_ptr<rgn::GroundStateSampler>,
                     std::pmr::memory_resource&);
    CompositionInput(const CompositionInput&) = delete;
    CompositionInput& operator=(const CompositionInput&) = delete;
    [[nodiscard]] const rgn::NavigationSourceComposition& view() const noexcept;

private:
    std::pmr::vector<rgn::NavigationSourcePort> ports_;
    std::pmr::vector<rgn::NavigationSourceTransfer> transfers_;
    std::pmr::vector<rgn::VolumeMovementVariant> variants_;
    std::pmr::vector<std::string_view> groundKeys_, volumeKeys_;
    rgn::NavigationSourceComposition view_{};
};
} // namespace rgn_c
