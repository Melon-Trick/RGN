#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <ground_query.h>
#include <mutex>
#include <vector>

namespace beyond_the_stars {

struct GroundNavigationProvider::Implementation {
    struct QueryTrace {
        GroundDebugQueryState state{GroundDebugQueryState::none};
        Vec3 start{};
        Vec3 goal{};
        Vec3 projectedStart{};
        Vec3 projectedGoal{};
        bool hasProjectedStart{};
        bool hasProjectedGoal{};
        dtPolyRef startReference{};
        dtPolyRef goalReference{};
        std::vector<dtPolyRef> corridor;
        std::vector<dtPolyRef> explored;
    };

    Implementation() = default;
    Implementation(const Implementation&) = delete;
    Implementation& operator=(const Implementation&) = delete;
    Implementation(Implementation&&) = delete;
    Implementation& operator=(Implementation&&) = delete;
    ~Implementation();

    dtNavMesh* mesh{};
    dtNavMeshQuery* query{};
    GroundField field{};
    GroundBuildSettings settings{};
    std::vector<GroundDebugLink> rejectedLinks;
    mutable std::mutex traceMutex;
    mutable QueryTrace lastTrace;
};

} // namespace beyond_the_stars
