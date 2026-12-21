// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../journey.h"
#include "simulation/movement_descriptions.h"

namespace rgn::studio::navigation_detail {
inline constexpr std::array modelKeys{simulation::demonstration::keys::walk,
                                      simulation::demonstration::keys::jump,
                                      simulation::demonstration::keys::dash,
                                      simulation::demonstration::keys::flight,
                                      simulation::demonstration::keys::transfer};

struct MixedGuideJunctions {
    std::array<std::size_t, 2 * std::tuple_size_v<decltype(MixedJourneySettings::ports)>>
        boundaries{};
    std::size_t size{};
    NavigationProblem problem{};

    std::span<const std::size_t> view() const noexcept {
        return std::span(boundaries).first(size);
    }
};

MixedGuideJunctions
mixedGuideJunctions(const MovementSequence&, const NavigationConfiguration&, WorkBudget&);
std::string_view modelKey(const NavigationConfiguration& profile,
                          const MovementModel& model) noexcept;
std::size_t allowedGuideModels(const NavigationConfiguration&,
                               std::span<const std::string>,
                               std::span<std::shared_ptr<const MovementModel>>);
NavigationSmoothing smoothGuide(NavigationPlan&,
                                const NavigationConfiguration&,
                                const JourneySettings&,
                                SourceRevision permissions,
                                SourceRevision output,
                                WorkBudget&);
}
