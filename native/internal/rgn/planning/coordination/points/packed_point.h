#pragma once

#include <rgn/planning/coordination/navigation_reservations.h>

#include <array>
#include <bit>
#include <cstdint>

namespace rgn::coordination_detail {
/// In-memory IEEE primitive representation, not a portable file/wire encoding.
/// Five uint32 words retain the three float coordinates and both native-order
/// words of the double timestamp. No unaligned double access, interpolation,
/// arithmetic, canonicalization or logical point removal. Encode/decode take
/// O(1) time/storage; every primitive bit, including signed zero, is retained.
struct PackedReservationPoint {
    std::array<std::uint32_t, 5> words;

    explicit PackedReservationPoint(NavigationTimedPoint point) noexcept {
        const auto seconds = std::bit_cast<std::array<std::uint32_t, 2>>(point.seconds);
        words = {std::bit_cast<std::uint32_t>(point.position.x),
                 std::bit_cast<std::uint32_t>(point.position.y),
                 std::bit_cast<std::uint32_t>(point.position.z),
                 seconds[0],
                 seconds[1]};
    }
    [[nodiscard]] NavigationTimedPoint value() const noexcept {
        return {{std::bit_cast<float>(words[0]),
                 std::bit_cast<float>(words[1]),
                 std::bit_cast<float>(words[2])},
                std::bit_cast<double>(std::array{words[3], words[4]})};
    }
};
static_assert(sizeof(PackedReservationPoint) == 5 * sizeof(std::uint32_t));
} // namespace rgn::coordination_detail
