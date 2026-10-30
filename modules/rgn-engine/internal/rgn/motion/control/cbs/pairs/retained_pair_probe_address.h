#pragma once
#include <rgn/motion/control/cbs/pairs/full_mask_pair_slot.h>
#include <rgn/motion/control/cbs/pairs/pair_query_identity.h>
#include <rgn/motion/control/cbs/pairs/pair_slot_encoding.h>

#include <bit>
namespace rgn::coordination_detail {
// One value conversion shared by paid retained reads and metadata selection.
// Nonempty route masks and zero ticks on ambiguous sides define the complete
// identity. No storage, certificate, allocation, work or host is involved.
struct CbsRetainedPairProbeAddress {
    CbsPairEstimateKey key, first;
    CbsPairEstimateKind kind;
    std::size_t hash;
    static std::optional<CbsRetainedPairProbeAddress> from(CbsRoutePairQuery query) noexcept {
        if (!query.firstRoutes || !query.secondRoutes)
            return std::nullopt;
        const auto scalar = CbsPairQueryIdentity::scalar(
            query.a,
            query.b,
            {static_cast<std::size_t>(std::countr_zero(query.firstRoutes)), query.firstTick},
            {static_cast<std::size_t>(std::countr_zero(query.secondRoutes)), query.secondTick});
        if (std::has_single_bit(query.firstRoutes) && std::has_single_bit(query.secondRoutes))
            return CbsRetainedPairProbeAddress{
                scalar, scalar, CbsPairEstimateKind::route, CbsPairQueryIdentity::slot(scalar)};
        const CbsPairEstimateKey key{query.a,
                                     query.b,
                                     query.firstRoutes,
                                     query.secondRoutes,
                                     query.firstTick,
                                     query.secondTick};
        if (!CbsPairSlotEncoding::admitted(key))
            return std::nullopt;
        return CbsRetainedPairProbeAddress{
            key, scalar, CbsPairEstimateKind::mask, CbsFullMaskPairSlot{}(scalar, key)};
    }
};
} // namespace rgn::coordination_detail
