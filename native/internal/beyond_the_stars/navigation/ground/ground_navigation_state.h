#pragma once

#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <atomic>
#include <ground_query.h>
#include <mutex>
#include <vector>

namespace beyond_the_stars {

struct GroundNavigationProvider::Implementation {
    struct QueryTrace {
        GroundDebugQueryState state{GroundDebugQueryState::none};
        GroundPathExtractionFailure extractionFailure{GroundPathExtractionFailure::none};
        Vec3 start{};
        Vec3 goal{};
        Vec3 projectedStart{};
        Vec3 projectedGoal{};
        bool hasProjectedStart{};
        bool hasProjectedGoal{};
        btsGroundQueryPolyRef startReference{};
        btsGroundQueryPolyRef goalReference{};
        std::vector<btsGroundQueryPolyRef> corridor;
        std::vector<btsGroundQueryPolyRef> explored;
    };

    Implementation();
    Implementation(const Implementation&) = delete;
    Implementation& operator=(const Implementation&) = delete;
    Implementation(Implementation&&) = delete;
    Implementation& operator=(Implementation&&) = delete;
    ~Implementation();

    // Released after the destructor frees the mesh/query and after rejected-link storage dies.
    RetainedMemoryBudget::Reservation retainedReservation;
    btsGroundQueryNavMesh* mesh{};
    std::uint64_t source{};
    btsGroundQueryNavMeshQuery* query{};
    // The cached query owns mutable node pools even for const path requests.
    mutable std::atomic_flag queryInUse;
    GroundField field{};
    GroundBuildSettings settings{};
    std::vector<GroundDebugLink> rejectedLinks;
    std::vector<std::uint16_t> polygonRegions;
    std::vector<Aabb> inspectionCells;
    bool inspectionCellsTruncated{};
    mutable std::mutex traceMutex;
    mutable QueryTrace lastTrace;
};

} // namespace beyond_the_stars
