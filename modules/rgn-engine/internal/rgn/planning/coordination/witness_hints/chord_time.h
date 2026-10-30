#pragma once
#include <rgn/planning/coordination/continuous_reservation_collision.h>
#include <rgn/planning/coordination/linear_separation.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
namespace rgn::coordination_detail {
// Pure candidate-time calculation, never a real trajectory contact certificate.
struct ReservationChordHintTime {
    std::optional<double> operator()(const std::pair<NavigationTimedPoint, NavigationTimedPoint>& a,
                                     const std::pair<NavigationTimedPoint, NavigationTimedPoint>& b,
                                     double radius) const {
        const double begin = std::max(a.first.seconds, b.first.seconds),
                     end = std::min(a.second.seconds, b.second.seconds);
        if (!(end > begin))
            return {};
        const auto p = position(a.first, a.second, begin), q = position(b.first, b.second, begin);
        const auto r = position(a.first, a.second, end), s = position(b.first, b.second, end);
        const LinearSeparation separation(p, q, r, s);
        if (!(separation.closestSquared() <= radius * radius))
            return {};
        return std::lerp(begin, end, separation.closestFraction());
    }
    template <class View>
    static auto chord(View view, std::size_t first, std::size_t last) {
        // These endpoints belong to travel. Use the index's shared time
        // conversion; final-hold interpretation remains in real certification.
        view.held = false;
        return std::pair{view.index->point(view, first), view.index->point(view, last)};
    }
};
} // namespace rgn::coordination_detail
