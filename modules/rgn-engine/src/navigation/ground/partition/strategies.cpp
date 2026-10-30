#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/partition/strategy.h>

#include <array>
#include <utility>
namespace rgn::ground::build_detail {
namespace {
constexpr foundation_detail::StaticAlgorithmTable partitions{
    std::array{std::pair{GroundRegionPartitioning::watershed, &watershed},
               std::pair{GroundRegionPartitioning::monotone, &monotone},
               std::pair{GroundRegionPartitioning::layers, &layers}}};
} // namespace
// Fixed enum lookup is O(1) time/stack, no allocation/callback/reclamation. The
// immutable catalogue retains exactly three function pointers; backend field
// allocation and partition costs remain in their existing algorithms. Ownership
// extraction only: preserve ordering, failures and the caller's configured limits.
RegionPartition regionPartition(GroundRegionPartitioning mode) noexcept {
    const auto* selected = partitions.find(mode);
    return selected ? *selected : nullptr;
}
} // namespace rgn::ground::build_detail
