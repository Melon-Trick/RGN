#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

#include <array>
#include <optional>
namespace rgn::coordination_detail {
struct CbsPairDepartureCorner {
    motion_detail::ReservationDepartureOption first, second;
};
// A copied certificate on the same immutable routes/window and admitted unary
// options. Every feasible fixed-route descendant dominates at least one lower
// corner. Corners need not themselves be feasible; unary holes and other pair
// constraints remain relaxed. Earliest ticks must be within [0,maximum].
// Radius zero retains the unary floor, including a scalar cutoff that never
// queried initial contact. No addition precedes the remaining-window check.
struct CbsPairDepartureEnvelope {
    CbsPairDepartureCorner base;
    std::size_t radius{}, maximum{};
    [[nodiscard]] std::array<std::optional<CbsPairDepartureCorner>, 2> lowerCorners() const {
        std::array<std::optional<CbsPairDepartureCorner>, 2> result;
        if (radius <= maximum - base.first.tick)
            result[0] =
                CbsPairDepartureCorner{{base.first.route, base.first.tick + radius}, base.second};
        if (radius <= maximum - base.second.tick)
            result[1] =
                CbsPairDepartureCorner{base.first, {base.second.route, base.second.tick + radius}};
        return result;
    }
};
// No envelope plus exact scalar noPath proves the fixed-route window empty.
// A partial/unknown exclusion falls back only to the already admitted unary
// envelope, never to an additive scalar gain. Own no snapshot, callback/cache
// or allocation. Consumers must evaluate their canonical whole objective and
// completely cover all permitted route pairs before publishing an aggregate.
struct CbsFixedPairEnvelopeEstimate {
    CbsPairEstimate scalar;
    std::optional<CbsPairDepartureEnvelope> envelope;
};
// Common synchronous preparation. No corners means missing unary options;
// conflicted means the injected exclusion must run. A copied scalar here is
// the unary value/cutoff, not a pair relaxation while conflicted is true.
struct CbsFixedPairAdmission {
    CbsPairEstimate scalar;
    std::optional<CbsPairDepartureCorner> options;
    bool conflicted{};
};
template <class Strategy, class Context>
concept CbsFixedPairAdmissionStrategy = requires(const Strategy& strategy,
                                                 Context& context,
                                                 std::size_t a,
                                                 std::size_t b,
                                                 motion_detail::ReservationDepartureOption first,
                                                 motion_detail::ReservationDepartureOption second,
                                                 double ceiling) {
    { strategy(context, a, b, first, second, ceiling) } -> std::same_as<CbsFixedPairAdmission>;
};
template <class Strategy, class Context>
concept CbsFixedPairEnvelopeStrategy = requires(const Strategy& strategy,
                                                Context& context,
                                                std::size_t a,
                                                std::size_t b,
                                                motion_detail::ReservationDepartureOption first,
                                                motion_detail::ReservationDepartureOption second,
                                                std::size_t maximum,
                                                double ceiling) {
    {
        strategy(context, a, b, first, second, maximum, ceiling)
    } -> std::same_as<CbsFixedPairEnvelopeEstimate>;
};
} // namespace rgn::coordination_detail
