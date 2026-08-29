#pragma once

/*
 * Derived from dynamicEDT3D.
 * SPDX-FileCopyrightText: 2011-2012 C. Sprunk, B. Lau, W. Burgard,
 * University of Freiburg
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Modified by BeyondTheStars contributors in 2026: modern contiguous storage,
 * bounded integer arithmetic, product-native types and obstacle-surface metric.
 */

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars::clearance_detail {

class DistancePropagation final {
public:
    DistancePropagation(Int3 dimensions, float maximumDistanceInVoxels);
    ~DistancePropagation();
    DistancePropagation(const DistancePropagation& other);
    DistancePropagation& operator=(const DistancePropagation& other);
    DistancePropagation(DistancePropagation&&) noexcept;
    DistancePropagation& operator=(DistancePropagation&&) noexcept;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] Int3 dimensions() const noexcept;
    [[nodiscard]] bool setOccupied(Int3 coordinate, bool occupied);
    void update();
    [[nodiscard]] bool occupied(Int3 coordinate) const noexcept;
    [[nodiscard]] float distanceInVoxels(Int3 coordinate) const noexcept;
    [[nodiscard]] std::optional<Int3> closestObstacle(
        Int3 coordinate) const noexcept;
    [[nodiscard]] std::size_t lastUpdateWorkItemCount() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars::clearance_detail
