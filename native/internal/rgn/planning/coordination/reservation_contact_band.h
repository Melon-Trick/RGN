#pragma once
#include <rgn/planning/coordination/reservation_trajectory_index.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace rgn::coordination_detail {
// Reuse a real contact's stationary segment across adjacent departure ticks.
// Every positive bit comes from the original continuous leaf oracle. The scan
// stops at a failed guess without claiming that the two full routes are clear.
class ReservationContactBand {
    using Index = ReservationTrajectoryIndex;
    // Pure admission of the existing positive-band scan. An unknown tick is
    // reachable only through the witness's known-positive component; a known
    // clear tick terminates that direction. If none is reachable, constructing
    // geometry cursors cannot produce a certificate. No oracle or new charge.
    static bool hasProbe(std::uint64_t known,
                         std::uint64_t hits,
                         std::size_t origin,
                         std::size_t last) noexcept {
        for (const int direction : {-1, 1})
            for (auto tick = static_cast<int>(origin) + direction;
                 tick >= 0 && tick <= static_cast<int>(last);
                 tick += direction) {
                const auto bit = std::uint64_t{1} << static_cast<unsigned>(tick);
                if ((known & bit) == 0)
                    return true;
                if ((hits & bit) == 0)
                    break;
            }
        return false;
    }
    class Cursor {
    public:
        template <class Expand>
        Cursor(Index::View view, double seconds, const Expand& expand) : view_(view) {
            const auto points = view.index->points();
            const auto end = std::upper_bound(points.begin(),
                                              points.end() - 1,
                                              seconds - view.delay,
                                              [&](double time, const NavigationTimedPoint& point) {
                                                  expand();
                                                  return time < point.seconds;
                                              });
            end_ = static_cast<std::size_t>(end - points.begin());
        }
        template <class Expand>
        auto shifted(double delay, double time, const Expand& expand) {
            view_.delay = delay;
            const auto size = view_.index->points().size();
            while (end_ + 1 < size && Index::point(view_, end_).seconds <= time) {
                expand();
                ++end_;
            }
            while (end_ > 0 && Index::point(view_, end_ - 1).seconds > time) {
                expand();
                --end_;
            }
            return Index::segment(view_, end_);
        }

    private:
        Index::View view_;
        std::size_t end_{};
    };

public:
    // moving.delay is the normalized signed-magnitude departure. fixed has zero
    // delay. The caller has already certified the relative-domain invariants.
    template <class Expand>
    static std::uint64_t certify(Index::View moving,
                                 Index::View fixed,
                                 double radius,
                                 double seconds,
                                 double quantum,
                                 std::size_t magnitude,
                                 std::size_t maximum,
                                 std::uint64_t known,
                                 std::uint64_t hits,
                                 const Expand& expand) {
        const auto base = magnitude - magnitude % 64;
        const auto last = std::min<std::size_t>(63, maximum - base);
        if (!hasProbe(known, hits, magnitude % 64, last))
            return 0;
        Cursor stationary(fixed, seconds, expand);
        const auto [bf, bl] = stationary.shifted(fixed.delay, seconds, expand);
        const Cursor initial(moving, seconds, expand);
        std::uint64_t result{};
        for (const int direction : {-1, 1}) {
            auto cursor = initial;
            for (auto tick = static_cast<int>(magnitude % 64) + direction;
                 tick >= 0 && tick <= static_cast<int>(last);
                 tick += direction) {
                const auto bit = std::uint64_t{1} << static_cast<unsigned>(tick);
                if ((known & bit) != 0) {
                    if ((hits & bit) == 0)
                        break;
                    continue;
                }
                const double delay =
                    static_cast<double>(base + static_cast<std::size_t>(tick)) * quantum;
                const auto [af, al] = cursor.shifted(delay, seconds, expand);
                expand();
                if (!firstConflict(af, al, bf, bl, radius))
                    break;
                result |= bit;
            }
        }
        return result;
    }
};
} // namespace rgn::coordination_detail
