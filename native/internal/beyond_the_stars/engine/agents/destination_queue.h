#pragma once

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
    [[nodiscard]] bool reset(Vec3 destination) {
        return reset(std::span<const Vec3>{&destination, 1});
    }

    [[nodiscard]] bool reset(std::span<const Vec3> destinations) {
        if (destinations.empty()
            || std::ranges::any_of(destinations, [](Vec3 value) { return !value.finite(); }))
            return false;
        destinations_.assign(destinations.begin(), destinations.end());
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
    std::deque<Vec3> destinations_;
};

} // namespace beyond_the_stars::runtime_detail
