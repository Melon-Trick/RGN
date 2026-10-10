#pragma once
#include <rgn/planning/coordination/witness_hints/chord_time.h>
#include <rgn/planning/coordination/witness_hints/global_chord.h>

#include <array>
#include <cstddef>
#include <optional>
namespace rgn::coordination_detail {
// Try the historical full-route chord first. If it misses, approximate the
// two travel halves by their chords. Curved paths may need these local hints;
// only the caller's real leaf checks can return a contact. Complete fallback
// belongs to the shared index adapter, including waiting and final holds.
struct ReservationPartitionedChordWitnessHints {
    template <class View, class Expand, class Visitor>
    std::optional<double>
    operator()(View a, View b, double radius, const Expand& expand, const Visitor& certify) const {
        if (const auto hit = ReservationGlobalChordWitnessHints{}(a, b, radius, expand, certify))
            return hit;
        const auto lastA = a.index->points().size() - 2, lastB = b.index->points().size() - 2;
        if (lastA < 2 || lastB < 2)
            return {};
        const std::array first{std::size_t{0}, lastA / 2, lastA},
            second{std::size_t{0}, lastB / 2, lastB};
        for (std::size_t i = 0; i < 2; ++i)
            for (std::size_t j = 0; j < 2; ++j) {
                expand();
                const auto ca = ReservationChordHintTime::chord(a, first[i], first[i + 1]);
                const auto cb = ReservationChordHintTime::chord(b, second[j], second[j + 1]);
                if (const auto time = ReservationChordHintTime{}(ca, cb, radius))
                    if (const auto hit = certify(*time))
                        return hit;
            }
        return {};
    }
};
} // namespace rgn::coordination_detail
