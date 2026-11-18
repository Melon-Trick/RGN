// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/configuration.h>
#include <rgn/planning/movement_search.h>

namespace rgn::navigation_detail {
bool allowsPartialRoute(NavigationPartialMode, SearchStatus) noexcept;
MovementStatus checkStationaryHold(
    const MovementModel&, const MovementCandidate&, MovementWorld&, MovementChecks, WorkContext&);

class PartialRouteSelector final : public SearchPrefixSelector {
public:
    PartialRouteSelector(MovementSource&,
                         MovementWorld&,
                         const MovementSequenceRequest&,
                         const NavigationPartialSettings&,
                         MovementChecks,
                         std::size_t maximumScratchBytes) noexcept;
    SearchPrefixScore score(SearchState, WorkContext&) override;
    SearchPrefixAdmission admit(SearchState, WorkContext&) override;
    std::optional<MovementState> accepted(SearchState) const noexcept;

private:
    MovementSource& source_;
    MovementWorld& world_;
    const MovementSequenceRequest& request_;
    const NavigationPartialSettings& settings_;
    MovementChecks checks_;
    const std::size_t maximumScratchBytes_;
    const double initialDistance_;
    std::optional<SearchState> scored_, accepted_;
    MovementState state_, stop_;
};
}
