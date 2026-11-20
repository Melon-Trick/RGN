// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search.h>
#include <rgn/world/volume.h>
#include <limits>

namespace rgn::movement_detail {
struct VolumeShortcut {
    SearchState from, target;
    std::size_t choice;
};

class VolumeShortcutActions {
public:
    static std::optional<VolumeShortcutActions>
    fit(std::uint64_t states, std::uint64_t choices, std::uint64_t ordinaryStride) noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        if (!states || !choices || !ordinaryStride || states > maximum / ordinaryStride)
            return {};
        const auto first = states * ordinaryStride;
        if (states > (maximum - first) / choices / states)
            return {};
        return VolumeShortcutActions{first, states, choices};
    }
    SearchAction encode(SearchState from, SearchState target, std::size_t choice) const noexcept {
        // O(1) integer arithmetic and storage. fit() checked the full domain
        // including the ordinary IDs. No table of tested or accepted links.
        return {first_ + (from.value * states_ + target.value) * choices_ + choice};
    }
    bool contains(SearchAction action) const noexcept {
        return action.value >= first_;
    }
    std::optional<VolumeShortcut> decode(SearchAction action) const noexcept {
        const auto encoded = action.value - first_;
        const auto pair = encoded / choices_;
        const auto from = pair / states_;
        if (from >= states_)
            return {};
        return VolumeShortcut{
            {from}, {pair % states_}, static_cast<std::size_t>(encoded % choices_)};
    }
    bool represents(SearchState from, SearchState target) const noexcept {
        return represents(from) && represents(target);
    }
    bool represents(SearchState state) const noexcept {
        return state.value < states_;
    }

private:
    VolumeShortcutActions(std::uint64_t first, std::uint64_t states, std::uint64_t choices) noexcept
        : first_(first), states_(states), choices_(choices) {}
    std::uint64_t first_, states_, choices_;
};

struct VolumeVisibility {
    SearchSourceStatus status;
    bool visible;
};
VolumeVisibility volumeVisibility(const Volume&, Vec3 from, Vec3 target, std::size_t, WorkContext&);
}
