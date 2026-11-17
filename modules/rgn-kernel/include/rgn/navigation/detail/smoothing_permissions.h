// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_sequence.h>
#include <rgn/planning/joined_movement.h>
#include <vector>

namespace rgn::navigation_detail {
inline rgn::MovementStatus
transferSmoothingModel(const rgn::MovementModel* model,
                       std::span<const rgn::MovementSourceLink> transfers,
                       rgn::WorkBudget& work) noexcept {
    for (const auto& transfer : transfers) {
        if (!work.consume(1))
            return rgn::MovementStatus::workLimit;
        if (transfer.model.get() == model)
            return rgn::MovementStatus::refused;
    }
    return rgn::MovementStatus::ready;
}

// P phases, T transfers and F explicit boundaries: O(P*(T+1)+F)
// charged work and O(1) scratch beyond the output in the caller's input PMR.
// Borrow each explicit boundary once. The actual compiler/world work is separate.
template <class Index>
rgn::MovementStatus mergeSmoothingJunctions(std::span<const rgn::PreparedMovementPhase> phases,
                                            std::span<const rgn::MovementSourceLink> transfers,
                                            std::size_t requested,
                                            Index index,
                                            std::size_t maximum,
                                            rgn::WorkBudget& work,
                                            std::pmr::vector<std::size_t>& output) {
    using enum rgn::MovementStatus;
    if (transfers.empty()) {
        for (std::size_t ordinal = 0; ordinal < requested; ++ordinal)
            output.push_back(index(ordinal));
        return ready;
    }
    std::size_t cursor{}, next{};
    const auto read = [&] {
        if (cursor == requested) {
            next = phases.size();
            return true;
        }
        const auto value = index(cursor++);
        if (value <= next || value >= phases.size())
            return false;
        next = value;
        return true;
    };
    if (!read())
        return invalidInput;
    for (std::size_t boundary = 1; boundary < phases.size(); ++boundary) {
        if (!work.consume(1))
            return workLimit;
        bool fixed = next == boundary;
        if (fixed && !read())
            return invalidInput;
        if (!fixed) {
            auto protectedModel =
                transferSmoothingModel(phases[boundary - 1].model.get(), transfers, work);
            if (protectedModel == ready)
                protectedModel =
                    transferSmoothingModel(phases[boundary].model.get(), transfers, work);
            if (protectedModel == workLimit)
                return workLimit;
            fixed = protectedModel == refused;
        }
        if (fixed) {
            if (output.size() == maximum)
                return memoryLimit;
            output.push_back(boundary);
        }
    }
    return ready;
}
}
