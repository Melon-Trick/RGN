#pragma once
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
namespace rgn::coordination_detail {
using CbsRelativeConflictKey = std::array<std::size_t, 5>;
// Metadata copies expose identity and presence only, never positive/clear
// certificate bits. The caller pays before reading a retained boolean result;
// unknown bits still call the unchanged charged physical oracle. No allocation,
// geometry, cache mutation, retained borrows or work budget belongs to selection.
struct CbsRelativeConflictMetadata {
    CbsRelativeConflictKey key;
    std::uint64_t known;
};
template <class Lookup>
concept CbsRelativeConflictMetadataLookup = requires(const Lookup& lookup) {
    { lookup(0) } noexcept -> std::same_as<CbsRelativeConflictMetadata>;
};
template <class Policy, class Lookup>
concept CbsRelativeConflictSlotSelection =
    CbsRelativeConflictMetadataLookup<Lookup>
    && requires(const Policy& policy, const Lookup& lookup, CbsRelativeConflictKey key) {
           // Positive capacity; result and all metadata lookups remain within capacity.
           { policy(1, 0, key, lookup) } noexcept -> std::same_as<std::size_t>;
       };
} // namespace rgn::coordination_detail
