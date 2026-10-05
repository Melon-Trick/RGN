#pragma once
#include <rgn/framework/memory/word_storage_contract.h>
#include <rgn/motion/control/reservation_pair_estimate_contract.h>
namespace rgn::coordination_detail {
// Query-local owner of independent uint32 metadata in the admitted cache pool.
// Empty before the first paid probe: requesting a view never initializes/grows
// storage, allocates or calls admission. Capacity is pinned after allocation.
// Zero-initialized words survive certificate writes, collisions and evictions;
// they confer no certificate or identity. Borrowed views expire with the owner.
// The consumer admits its extent and owns synchronization, reset and semantics.
template <class Owner>
concept CbsPairMetadataOwner =
    CbsPairMinimumProbeStorage<Owner> && requires(Owner& owner, const Owner& readonly) {
        { owner.metadataWords() } noexcept;
        { readonly.metadataWords() } noexcept;
        requires foundation_detail::WordStorageWritable<decltype(owner.metadataWords())>;
        requires foundation_detail::WordStorageReadable<decltype(readonly.metadataWords())>;
        requires(!foundation_detail::WordStorageWritable<decltype(readonly.metadataWords())>);
    };
} // namespace rgn::coordination_detail
