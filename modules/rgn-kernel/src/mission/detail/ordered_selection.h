// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/condition.h>

namespace rgn::mission_detail {
struct OrderedSelection {
    DecisionStatus status;
    std::optional<std::size_t> index;
    bool unknown{};
};

// Scan only the presented range. A false read skips a candidate. An unknown
// read reserves its precedence, and a refused read preserves its cause.
template <class Read>
OrderedSelection selectOrdered(std::size_t first, std::size_t last, Read read) noexcept {
    for (auto index = first; index < last; ++index) {
        const auto result = read(index);
        if (result.status != DecisionStatus::ready)
            return {result.status, index};
        if (result.truth == ConditionTruth::trueValue)
            return {DecisionStatus::ready, index};
        if (result.truth == ConditionTruth::unknown)
            return {DecisionStatus::waitingForObservation, index, true};
    }
    return {DecisionStatus::ready, {}};
}
}
