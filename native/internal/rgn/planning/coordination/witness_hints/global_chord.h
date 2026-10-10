#pragma once
#include <rgn/planning/coordination/witness_hints/chord_time.h>
#include <rgn/planning/coordination/witness_hints/contract.h>

#include <optional>
namespace rgn::coordination_detail {
struct ReservationGlobalChordWitnessHints {
    template <class View, class Expand, class Visitor>
    std::optional<double>
    operator()(View a, View b, double radius, const Expand&, const Visitor& certify) const {
        const auto first = ReservationChordHintTime::chord(a, 0, a.index->points().size() - 2);
        const auto second = ReservationChordHintTime::chord(b, 0, b.index->points().size() - 2);
        if (const auto time = ReservationChordHintTime{}(first, second, radius))
            return certify(*time);
        return {};
    }
};
} // namespace rgn::coordination_detail
