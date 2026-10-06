#pragma once
#include <rgn/motion/control/reservation_pair_estimate_contract.h>

namespace rgn::coordination_detail {
// Metadata-only selection within one synchronized immutable query snapshot.
// True means the addressed slot currently retains the complete relaxation for
// the entire route or aggregate identity, including noPath. Partial estimates,
// collisions, unsupported identities and unadmitted storage return false.
// No admission, allocation, host call, charge, mutation or certificate escapes.
// Query kinds are route and mask; other storage discriminators return false.
// Presence can change on the next paid probe: it never certifies a cost, a
// positive edge, feasibility or a bound. Consumers still use the charged port
// before consuming any estimate. Owner and synchronization stay query-local.
template <class Storage>
concept CbsPairRetainedIdentityStorage = requires(
    const Storage& storage, CbsPairEstimateKey key, CbsPairEstimateKind kind, std::size_t hash) {
    { storage.retainsComplete(key, kind, hash) } noexcept -> std::same_as<bool>;
};
} // namespace rgn::coordination_detail
