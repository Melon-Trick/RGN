#pragma once
#include <rgn/motion/control/cbs/retained_pair_probe_address.h>
#include <rgn/motion/control/reservation_pair_metadata_contract.h>
#include <rgn/motion/control/reservation_pair_positive_observation_contract.h>
namespace rgn::coordination_detail {
// One stable borrowed owner facade, no extra pointer, admission or certificate.
template <CbsPairMetadataOwner Owner>
class CbsPairMetadataSource {
    Owner* owner_;

public:
    explicit CbsPairMetadataSource(Owner& owner) noexcept : owner_(&owner) {}
    auto operator()() const noexcept {
        return owner_->metadataWords();
    }
    void record(CbsRoutePairQuery query) const noexcept
        requires CbsPairPositiveObservationStorage<Owner>
    {
        const auto address = CbsRetainedPairProbeAddress::from(query);
        if (address)
            owner_->recordPositive(address->key, address->kind, address->hash);
    }
    bool retained(CbsRoutePairQuery query) const noexcept
        requires CbsPairPositiveObservationStorage<Owner>
    {
        const auto address = CbsRetainedPairProbeAddress::from(query);
        return address && owner_->retainsPositive(address->key, address->kind, address->hash);
    }
};
} // namespace rgn::coordination_detail
