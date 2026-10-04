#pragma once
#include <rgn/motion/control/reservation_route_mask_storage_contract.h>
namespace rgn::coordination_detail {
template <std::unsigned_integral Word>
struct ReservationUnsignedRouteMaskWord {
    using Storage = Word;
    bool supports(std::size_t count) const {
        return count > 0 && count <= std::numeric_limits<Word>::digits;
    }
    Word store(std::uint64_t mask) const {
        return storeReservationRouteMask<Word>(mask);
    }
};
} // namespace rgn::coordination_detail
