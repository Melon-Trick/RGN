#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
namespace rgn::coordination_detail {
// Pure bounded address selection for an admitted aggregate and its first scalar.
// Identity/completeness remain checked by storage; a hash is never a certificate.
// No geometry, storage, allocation or work credit. Composition chooses the key
// policy; one physical read returns both probe values or misses. An aggregate
// selected away from its ordinary scalar slot may need a fresh calculation,
// never an uncharged second read. All public key bits are input unchanged.
template <class Selector>
concept CbsPairSlotSelection = requires(
    const Selector& selector, const CbsPairEstimateKey& first, const CbsPairEstimateKey& minimum) {
    { selector(first, minimum) } -> std::same_as<std::size_t>;
};
} // namespace rgn::coordination_detail
