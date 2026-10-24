#pragma once
#include <cstdint>
class rgnGroundBuildContext;
struct rgnGroundBuildCompactHeightfield;
namespace rgn {
enum class GroundRegionPartitioning : std::uint32_t;
namespace ground::build_detail {
// Borrowed synchronous stage over one PRIVATE compact field. Metadata is frozen
// for this call; context/field outlive it. A false result may leave partial private
// work, which the owning builder discards. No provider publication, retained
// inputs, callback/allocator replacement, fallback or new grant belongs here.
struct RegionPartitionInput {
    rgnGroundBuildContext& context;
    rgnGroundBuildCompactHeightfield& field;
    std::int64_t minimumRegionArea;
    std::int64_t mergedRegionArea;
};
using RegionPartition = bool (*)(const RegionPartitionInput&);
// Providers partition their complete compact field. Streaming overlap/clipping
// is composed elsewhere; zero is the existing structural border invariant.
inline constexpr int partitionBorderCells = 0;
[[nodiscard]] RegionPartition regionPartition(GroundRegionPartitioning) noexcept;
bool watershed(const RegionPartitionInput&);
bool monotone(const RegionPartitionInput&);
bool layers(const RegionPartitionInput&);
} // namespace ground::build_detail
} // namespace rgn
