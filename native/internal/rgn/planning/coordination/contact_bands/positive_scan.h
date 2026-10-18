#pragma once
#include <rgn/planning/coordination/contact_bands/probe_contract.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace rgn::coordination_detail {
// Shared admission, word boundaries and bidirectional positive scan. Strategy
// guesses are local; known clear ticks stop a direction, never get overwritten.
template <class Factory>
class ReservationPositiveContactBand {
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

public:
    // moving.delay is the normalized signed-magnitude departure. fixed has zero
    // delay. The caller has already certified the relative-domain invariants.
    template <class Expand>
    static std::uint64_t certify(Index::View moving,
                                 Index::View fixed,
                                 framework_detail::LinearRadiusSum radius,
                                 double seconds,
                                 double quantum,
                                 std::size_t magnitude,
                                 std::size_t maximum,
                                 std::uint64_t known,
                                 std::uint64_t hits,
                                 const Expand& expand,
                                 const Factory& factory = {}) {
        const auto base = magnitude - magnitude % 64;
        const auto last = std::min<std::size_t>(63, maximum - base);
        if (!hasProbe(known, hits, magnitude % 64, last))
            return 0;
        static_assert(ReservationContactBandProbeFactory<Factory, Expand>);
        const auto initial = factory(moving, fixed, seconds, expand);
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
                if (!cursor(delay, radius, expand))
                    break;
                result |= bit;
            }
        }
        return result;
    }
};
} // namespace rgn::coordination_detail
