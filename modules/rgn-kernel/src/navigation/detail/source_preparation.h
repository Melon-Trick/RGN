// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/navigation.h>
#include <rgn/planning/joined_movement.h>
namespace rgn {
namespace navigation_detail {
struct CompositionInputStatistics {
    std::size_t movementKeys{}, keyBytes{}, activePorts{};
};
CompositionInputStatistics
checkComposition(const NavigationSourceComposition&,
                 WorkBudget&,
                 NavigationRoutingDomains = NavigationRoutingDomains::groundAndVolume);
}

// Common result for both terminals; source alias pins all child dependencies,
// even if a registered solver retains it after the navigation owner retires.
struct NavigationBuilder::PreparedSource {
    std::shared_ptr<MovementSource> source;
    SearchState initial, terminal;
    MovementState initialState, terminalState;
    std::size_t residentBytes{}, peakBytes{}, controlBytes{};
    std::optional<std::uint64_t> canonicalStateCount;
    std::optional<NavigationSourceCompositionStatistics> composition;
    std::span<const SearchState> ports;
    std::shared_ptr<const std::pmr::vector<MovementSourceLink>> transfers;
    MovementSearchCoverage::Goal goalCoverage{MovementSearchCoverage::Goal::available};
};
struct NavigationBuilder::RankedEndpoints {
    std::span<const NavigationDestination> input;
    std::span<DestinationCandidate> canonical;
    std::pmr::memory_resource& scratch;
};
struct NavigationBuilder::RankedOpening {
    const PreparedSource& source;
    SearchState goal;
    SourceRevision graph, world;
};
}
