#pragma once

#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cstddef>
#include <deque>
#include <span>

namespace beyond_the_stars::runtime_detail {

/// Shared ordered-destination contract for every native navigation runtime.
///
/// Validation, retargeting and advancement live here so Engine and Navigator cannot develop
/// subtly different waypoint semantics.
class DestinationQueue final {
public:
    explicit DestinationQueue(const RetainedMemoryBudget* budget = nullptr)
        : destinations_(foundation_detail::SharedBudgetAllocator<Vec3>{budget}) {}

    [[nodiscard]] bool reset(Vec3 destination) {
        return reset(std::span<const Vec3>{&destination, 1});
    }

    [[nodiscard]] bool reset(std::span<const Vec3> destinations) {
        if (destinations.empty()
            || std::ranges::any_of(destinations, [](Vec3 value) { return !value.finite(); }))
            return false;
        if (destinations_.empty()) {
            // Prepared Engine queues need no second empty deque. On failure their logical
            // contents return to empty; any retained capacity remains charged by its allocator.
            try {
                // Append into the existing back block. Range assignment may insert at the front
                // and retain a second block even for a single waypoint (libstdc++).
                for (const auto destination : destinations)
                    destinations_.push_back(destination);
            } catch (...) {
                destinations_.clear();
                throw;
            }
        } else {
            decltype(destinations_) prepared(
                destinations.begin(), destinations.end(), destinations_.get_allocator());
            destinations_.swap(prepared);
        }
        return true;
    }

    [[nodiscard]] bool append(Vec3 destination) {
        if (!destination.finite())
            return false;
        destinations_.push_back(destination);
        return true;
    }

    [[nodiscard]] bool retarget(Vec3 destination) {
        if (destinations_.empty() || !destination.finite())
            return false;
        destinations_.front() = destination;
        return true;
    }

    /// Consumes the current destination and reports whether another one remains.
    [[nodiscard]] bool advance() {
        if (destinations_.empty())
            return false;
        destinations_.pop_front();
        return !destinations_.empty();
    }

    [[nodiscard]] const Vec3* current() const noexcept {
        return destinations_.empty() ? nullptr : &destinations_.front();
    }

    [[nodiscard]] bool empty() const noexcept {
        return destinations_.empty();
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return destinations_.size();
    }
    void clear() noexcept {
        destinations_.clear();
    }
    /// Publishes an already prepared queue without allocating or losing the previous queue on
    /// failure.
    void swap(DestinationQueue& other) noexcept {
        destinations_.swap(other.destinations_);
    }

private:
    // Both waypoint blocks and the implementation's rebound pointer map are admitted before
    // allocation. The ledger follows their lifetime, including capacity retained after clear.
    std::deque<Vec3, foundation_detail::SharedBudgetAllocator<Vec3>> destinations_;
};

} // namespace beyond_the_stars::runtime_detail
