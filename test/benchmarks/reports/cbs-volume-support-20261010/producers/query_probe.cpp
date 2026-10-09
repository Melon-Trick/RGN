#include <rgn/planning/core/navigation_planner.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume_builder.h>
#include <rgn_editor/actors/body.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "allocation_probe.h"

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto document = rgn_editor::loadDocument(argv[1]);
    rgn::VolumeBuildSettings settings;
    settings.voxelSize = document.voxelSize;
    const auto built = rgn::VolumeBuilder{}.build(document.bounds(), rgn::TriangleSoup(document.triangles), settings);
    if (!built) return 1;
    const auto& actor = document.actors.front();
    auto options = actor.query;
    options.hierarchy.enabled = false;
    options.traversal.agentRadius = rgn_editor::bodyClearanceRadius(actor.body, actor.profile.radius, actor.profile.height, false);
    actor.controller.motionPlan.routing.apply(options, options.traversal.agentRadius);
    options.trajectory.maximumSpeed = actor.profile.maximumSpeed;
    options.trajectory.maximumLateralAcceleration = actor.profile.maximumAcceleration;
    std::cout << std::setprecision(10);
    for (int direction=0; direction<2; ++direction) {
        const auto start = direction ? actor.goal : actor.start;
        const auto goal = direction ? actor.start : actor.goal;
        allocation_probe::allocations = allocation_probe::allocatedBytes = 0;
        allocation_probe::measuring = true;
        const auto begun = std::chrono::steady_clock::now();
        const auto result = rgn::NavigationPlanner::findPath(*built.volume, start, goal, options);
        const auto ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begun).count();
        allocation_probe::measuring = false;
        if (!result) return 1;
        std::uint64_t checksum{};
        for (const auto& point: result.path.points)
            checksum = checksum*1664525U + static_cast<std::uint64_t>(point.voxel.x+1) + 257U*static_cast<std::uint64_t>(point.voxel.y+1) + 65537U*static_cast<std::uint64_t>(point.voxel.z+1);
        const auto prefix = std::string("direction_")+std::to_string(direction)+"_";
        std::cout << prefix << "query_ms=" << ms << '\n'
                  << prefix << "cost=" << result.path.cost << '\n'
                  << prefix << "length=" << result.path.length << '\n'
                  << prefix << "checksum=" << checksum << '\n'
                  << prefix << "points=" << result.path.points.size() << '\n'
                  << prefix << "expanded=" << result.path.expandedNodes << '\n'
                  << prefix << "line_of_sight=" << result.path.lineOfSightChecks << '\n'
                  << prefix << "allocations=" << allocation_probe::allocations << '\n'
                  << prefix << "bytes=" << allocation_probe::allocatedBytes << '\n';
    }
    return 0;
}
