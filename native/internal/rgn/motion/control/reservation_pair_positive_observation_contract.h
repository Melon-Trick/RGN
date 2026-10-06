#pragma once
#include <rgn/motion/control/reservation_pair_retained_identity_contract.h>
namespace rgn::coordination_detail {
// Query-local provenance of an already paid, complete, positive observation.
// recordPositive requires the caller to have observed a strictly positive
// impact for exactly this identity. It neither admits storage nor yields a cost certificate.
// Route and aggregate observations are independent; publication invalidates
// both, including identical-key publication. Evicted/incomplete/noPath decline.
// True only permits a paid probe; current positivity must still be verified.
template <class Storage>
concept CbsPairPositiveObservationStorage = CbsPairRetainedIdentityStorage<Storage>
                                            && requires(Storage& storage,
                                                        const Storage& retained,
                                                        CbsPairEstimateKey key,
                                                        CbsPairEstimateKind kind,
                                                        std::size_t hash) {
                                                   {
                                                       storage.recordPositive(key, kind, hash)
                                                   } noexcept -> std::same_as<void>;
                                                   {
                                                       retained.retainsPositive(key, kind, hash)
                                                   } noexcept -> std::same_as<bool>;
                                               };
} // namespace rgn::coordination_detail
