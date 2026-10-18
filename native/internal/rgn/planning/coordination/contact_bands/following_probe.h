#pragma once
#include <rgn/planning/coordination/contact_bands/fixed_probe.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>

namespace rgn::coordination_detail {
class ReservationFollowingContactProbe {
    using Index = ReservationTrajectoryIndex;
    ReservationFixedContactProbe primary_;
    ReservationContactCursor moving_, fixed_;
    std::pair<NavigationTimedPoint, NavigationTimedPoint> movingSegment_, fixedSegment_;
    double seconds_, delay_;
    static std::array<std::size_t, 3> nearby(std::size_t end, std::size_t count) {
        constexpr auto absent = std::numeric_limits<std::size_t>::max();
        return {end, end + 1 < count ? end + 1 : absent, end ? end - 1 : absent};
    }
    static auto velocity(const std::pair<NavigationTimedPoint, NavigationTimedPoint>& pair) {
        const double duration = pair.second.seconds - pair.first.seconds;
        if (!(duration > 0))
            return std::array<double, 3>{};
        return std::array<double, 3>{(static_cast<double>(pair.second.position.x)
                                      - static_cast<double>(pair.first.position.x))
                                         / duration,
                                     (static_cast<double>(pair.second.position.y)
                                      - static_cast<double>(pair.first.position.y))
                                         / duration,
                                     (static_cast<double>(pair.second.position.z)
                                      - static_cast<double>(pair.first.position.z))
                                         / duration};
    }
    // A hint only: for an interior first contact between affine segments,
    // implicit differentiation of |pa(t-D)-pb(t)|^2=r^2 gives
    // dt/dD = dot(separation, va) / dot(separation, va-vb).
    // Clipped/held endpoints and singular slopes retain the old hint;
    // nonfinite predictions reuse the witness. CCD certifies every proposal.
    double predicted(double delay) const {
        const auto va = velocity(movingSegment_), vb = velocity(fixedSegment_);
        double closestNumerator{}, closestDenominator{};
        double entryNumerator{}, entryDenominator{};
        const auto begin = std::max(movingSegment_.first.seconds, fixedSegment_.first.seconds);
        const auto end = std::min(movingSegment_.second.seconds, fixedSegment_.second.seconds);
        const bool interior =
            seconds_ > begin && seconds_ < end
            && (!moving_.view().held || movingSegment_.second.seconds != moving_.view().horizon);
        const auto a = movingSegment_.first.position, b = fixedSegment_.first.position;
        const std::array<double, 3> offset{static_cast<double>(a.x) - static_cast<double>(b.x),
                                           static_cast<double>(a.y) - static_cast<double>(b.y),
                                           static_cast<double>(a.z) - static_cast<double>(b.z)};
        for (std::size_t axis = 0; axis < 3; ++axis) {
            const double relative = va[axis] - vb[axis];
            closestNumerator += va[axis] * relative;
            closestDenominator += relative * relative;
            const double separation = offset[axis]
                                      + va[axis] * (seconds_ - movingSegment_.first.seconds)
                                      - vb[axis] * (seconds_ - fixedSegment_.first.seconds);
            entryNumerator += separation * va[axis];
            entryDenominator += separation * relative;
        }
        const double closest = closestDenominator > 0 ? closestNumerator / closestDenominator : 0;
        const double slope =
            interior && entryDenominator < 0 ? entryNumerator / entryDenominator : closest;
        const double result = seconds_ + (delay - delay_) * slope;
        return std::isfinite(result) ? result : seconds_;
    }
    void remember(std::pair<NavigationTimedPoint, NavigationTimedPoint> a,
                  std::pair<NavigationTimedPoint, NavigationTimedPoint> b,
                  double seconds,
                  double delay) {
        movingSegment_ = a;
        fixedSegment_ = b;
        seconds_ = seconds;
        delay_ = delay;
    }
    static bool contains(const std::pair<NavigationTimedPoint, NavigationTimedPoint>& segment,
                         double time) noexcept {
        return time >= segment.first.seconds && time < segment.second.seconds;
    }
    template <class Expand>
    std::optional<double>
    follow(double delay, framework_detail::LinearRadiusSum radius, const Expand& expand) {
        const double time = predicted(delay);
        // Pure local admission: a prediction inside both already-checked leaves
        // offers no new primary pair. Decline without constructing another
        // geometry query or asserting anything about the complete routes.
        if (contains(primary_.moving().segment(), time)
            && contains(primary_.fixed().segment(), time))
            return {};
        expand();
        static_cast<void>(moving_.shifted(delay, time, expand));
        static_cast<void>(fixed_.shifted(fixed_.view().delay, time, expand));
        const auto ma = nearby(moving_.end(), moving_.view().index->points().size());
        const auto mb = nearby(fixed_.end(), fixed_.view().index->points().size());
        for (const auto ae : ma)
            for (const auto be : mb) {
                if (ae == std::numeric_limits<std::size_t>::max()
                    || be == std::numeric_limits<std::size_t>::max())
                    continue;
                // primary_ already tested these immutable leaves at this same
                // delay/radius and declined. Cursor lookup times choose ends;
                // they never change the segment geometry. Avoid its duplicate
                // query and charge; every other neighbor stays in order.
                if (ae == primary_.moving().end() && be == primary_.fixed().end())
                    continue;
                const auto a = Index::segment(moving_.view(), ae),
                           b = Index::segment(fixed_.view(), be);
                expand();
                if (const auto hit = firstConflict(a.first, a.second, b.first, b.second, radius)) {
                    remember(a, b, *hit, delay);
                    return hit;
                }
            }
        return {};
    }

public:
    explicit ReservationFollowingContactProbe(ReservationFixedContactProbe primary)
        : primary_(primary), moving_(primary.moving()), fixed_(primary.fixed()),
          movingSegment_(moving_.segment()), fixedSegment_(fixed_.segment()),
          seconds_(primary.seconds()), delay_(moving_.view().delay) {}
    template <class Expand>
    std::optional<double>
    operator()(double delay, framework_detail::LinearRadiusSum radius, const Expand& expand) {
        if (const auto hit = primary_(delay, radius, expand)) {
            remember(primary_.moving().segment(), primary_.fixed().segment(), *hit, delay);
            return hit;
        }
        return follow(delay, radius, expand);
    }
};

struct ReservationFollowingContactProbeFactory {
    template <class Expand>
    auto operator()(ReservationTrajectoryIndex::View moving,
                    ReservationTrajectoryIndex::View fixed,
                    double seconds,
                    const Expand& expand) const {
        return ReservationFollowingContactProbe(
            ReservationFixedContactProbeFactory{}(moving, fixed, seconds, expand));
    }
};
} // namespace rgn::coordination_detail
