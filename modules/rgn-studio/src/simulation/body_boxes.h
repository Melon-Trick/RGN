// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/world/geometry.h>
#include <rgn/support/interval_arithmetic.h>
#include <cmath>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace rgn::studio::simulation {
// Fixed orientation in the trajectory frame. Shapes are relative to the same
// body reference position and immutable once built.
// P parts cost O(P) construction and retained payload for a compound; copies
// share the immutable payload in O(1) time/space. A single box is inline.
// Allocator overhead, the control block and the input span are excluded.
class BodyBoxes {
public:
    explicit BodyBoxes(Vec3 half) : envelope_(centered(half)) {}
    BodyBoxes(std::span<const Aabb> parts, std::size_t maximumBytes) : envelope_(first(parts)) {
        if (parts.size() > 1 && parts.size() > maximumBytes / sizeof(Aabb))
            throw std::length_error("Body box storage limit");
        for (const auto& part : parts) {
            const auto low = part.minimum(), high = part.maximum();
            if (low.x >= high.x || low.y >= high.y || low.z >= high.z)
                throw std::invalid_argument("Empty body part");
            envelope_ = envelope_.merged(part);
        }
        if (parts.size() > 1) {
            auto owned = std::make_shared<const std::vector<Aabb>>(parts.begin(), parts.end());
            if (owned->capacity() > maximumBytes / sizeof(Aabb))
                throw std::length_error("Retained body box storage limit");
            parts_ = std::move(owned);
        }
    }
    const Aabb& envelope() const noexcept {
        return envelope_;
    }
    double bottomOffset() const noexcept {
        return -envelope_.minimum().y;
    }
    std::span<const Aabb> parts() const noexcept {
        return parts_ ? std::span<const Aabb>(*parts_) : std::span<const Aabb>(&envelope_, 1);
    }
    std::size_t retainedBytes() const noexcept {
        return parts_ ? parts_->capacity() * sizeof(Aabb) : 0;
    }

private:
    Aabb envelope_;
    std::shared_ptr<const std::vector<Aabb>> parts_;
    static Aabb centered(Vec3 half) {
        const auto box = Aabb::fromCorners(Vec3{} - half, half);
        if (!box)
            throw std::invalid_argument("Invalid centered body box");
        return *box;
    }
    static Aabb first(std::span<const Aabb> parts) {
        if (parts.empty())
            throw std::invalid_argument("Body has no boxes");
        return parts.front();
    }
};

namespace body_detail {
// FastTwoSum after sorting by magnitude. For one binary64 addition rounded
// to nearest, the residual gives the exact direction of rounding. O(1)
// time/space, with gradual underflow and no reassociation or excess precision.
inline interval_detail::Interval sumBounds(double first, double second) {
    if (std::abs(first) < std::abs(second))
        std::swap(first, second);
    const auto rounded = first + second;
    if (!std::isfinite(rounded))
        return interval_detail::invalid();
    const auto residual = second - (rounded - first);
    return {residual < 0 ? interval_detail::down(rounded) : rounded,
            residual > 0 ? interval_detail::up(rounded) : rounded};
}
}

// The exterior contains every placement under the reference bounds. The
// interior lies in every placement. Both are O(1), allocation-free.
inline std::optional<Aabb> outerBodyBox(const Aabb& reference, const Aabb& part) {
    using body_detail::sumBounds;
    const auto low = reference.minimum(), high = reference.maximum();
    const auto a = part.minimum(), b = part.maximum();
    return Aabb::fromCorners(
        {sumBounds(low.x, a.x).lo, sumBounds(low.y, a.y).lo, sumBounds(low.z, a.z).lo},
        {sumBounds(high.x, b.x).hi, sumBounds(high.y, b.y).hi, sumBounds(high.z, b.z).hi});
}
inline std::optional<Aabb> innerBodyBox(const Aabb& reference, const Aabb& part) {
    using body_detail::sumBounds;
    const auto low = reference.maximum(), high = reference.minimum();
    const auto a = part.minimum(), b = part.maximum();
    return Aabb::fromCorners(
        {sumBounds(low.x, a.x).hi, sumBounds(low.y, a.y).hi, sumBounds(low.z, a.z).hi},
        {sumBounds(high.x, b.x).lo, sumBounds(high.y, b.y).lo, sumBounds(high.z, b.z).lo});
}
} // namespace rgn::studio::simulation
