
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/plugins/plugin_geometry_conversion.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#include <beyond_the_stars/planning/dynamic/navigation_dynamic_replanner.h>
#include <beyond_the_stars/planning/dynamic/replan_setup.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <ratio>
#include <stdexcept>
#include <vector>
using namespace beyond_the_stars;
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void compare(BtsNavigationVolume& volume,
             const Path& original,
             NavigationReplanLevel level,
             bool partial = true,
             std::ostream* evidence = nullptr) {
    BtsNavigationPath path{original};
    BtsNavigationPathQuery query = BTS_NAVIGATION_PATH_QUERY_INIT;
    query.start = plugin_detail::convert(original.points.front().position);
    query.goal = plugin_detail::convert(original.points.back().position);
    BtsReplanSettings config = BTS_REPLAN_SETTINGS_INIT;
    config.enable_partial_replan = partial ? 1 : 0;
    auto settings = replanSettings([&](auto& setup) {
        setup.maximumValidatedSegments(64).maximumRepairCandidates(16).enablePartialReplan(partial);
    });
    const auto expected = NavigationDynamicReplanner{}.repair(*volume.value,
                                                              original,
                                                              original.points.front().position,
                                                              original.points.back().position,
                                                              {},
                                                              settings);
    check(expected.level == level, "fixture escalation");
    BtsNavigationReplan* result{};
    const auto started = std::chrono::steady_clock::now();
    check(bts_navigation_volume_repair(&volume, &path, &query, &config, &result) == 0,
          "repair ABI");
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
            .count();
    BtsReplanInfo info{};
    info.struct_size = sizeof(info);
    info.struct_version = 1;
    check(bts_navigation_replan_info(result, &info) == 0, "repair info");
    check(info.level == static_cast<uint32_t>(expected.level)
              && info.status == static_cast<uint32_t>(expected.query.status)
              && info.rejoin_point_index == expected.rejoinPointIndex
              && info.validated_segments == expected.validatedSegments
              && info.repair_candidates_evaluated == expected.repairCandidatesEvaluated
              && info.reused_path_points == expected.reusedPathPoints
              && info.searched_nodes == expected.searchedNodes,
          "complete counters and status parity");
    uint64_t size{};
    check(bts_navigation_replan_message(result, nullptr, 0, &size) == 0, "message size");
    std::vector<char> message(static_cast<std::size_t>(size));
    check(bts_navigation_replan_message(result, message.data(), size, &size) == 0
              && std::string(message.begin(), message.end()) == expected.query.message,
          "message parity");
    BtsNavigationPath* repaired{};
    check(bts_navigation_replan_path(result, &repaired)
              == (expected.query.path.empty() ? BTS_NAVIGATION_NOT_READY : BTS_NAVIGATION_SUCCESS),
          "optional path");
    if (evidence && repaired) {
        for (int kind = 0; kind < 2; ++kind) {
            const auto& points = kind == 0 ? original.points : repaired->value.points;
            for (const auto& point : points)
                *evidence << static_cast<int>(level) << ',' << kind << ',' << point.position.x
                          << ',' << point.position.y << ',' << point.position.z << ',' << elapsed
                          << ',' << info.searched_nodes << ',' << info.reused_path_points << '\n';
        }
    }
    bts_navigation_replan_destroy(result);
    if (repaired) {
        check(repaired->value.points.size() == expected.query.path.points.size(),
              "independent path");
        for (std::size_t i = 0; i < repaired->value.points.size(); ++i) {
            check(repaired->value.points[i].position == expected.query.path.points[i].position,
                  "same route");
            if (i)
                check(NavigationRaycaster::lineOfSight(*volume.value,
                                                       repaired->value.points[i - 1].position,
                                                       repaired->value.points[i].position),
                      "repaired segment visibility");
        }
        bts_navigation_path_destroy(repaired);
    }
    check(path.value.points.size() == original.points.size(), "original unchanged");
    config.maximum_repair_candidates = 0;
    result = nullptr;
    check(bts_navigation_volume_repair(&volume, &path, &query, &config, &result)
                  == BTS_NAVIGATION_INVALID_ARGUMENT
              && !result,
          "invalid budget refusal");
}
void run(std::ostream* evidence) {
    BtsNavigationVolume volume{Volume::empty({{-4, -4, -4}, {4, 4, 4}}, {.5F}).volume};
    Path path;
    path.points = {{{-3.5F, -2, 0}, volume.value->id()},
                   {{-1, -2, 0}, volume.value->id()},
                   {{1, -2, 0}, volume.value->id()},
                   {{3, -2, 0}, volume.value->id()},
                   {{3, 2, 0}, volume.value->id()}};
    path.volumeRevision = volume.value->revision();
    compare(volume, path, NavigationReplanLevel::localAvoidance);
    Path semantic = path;
    semantic.discontinuities = {{17, 27, 1, 2}};
    compare(volume, semantic, NavigationReplanLevel::failed);
    volume.value->setOccupied({{-.5F, -3, -1}, {.5F, -.5F, 1}}, true);
    compare(volume, path, NavigationReplanLevel::partialReplan, true, evidence);
    compare(volume, path, NavigationReplanLevel::fullReplan, false, evidence);
    std::reverse(path.points.begin(), path.points.end());
    compare(volume, path, NavigationReplanLevel::fullReplan, false);
    volume.value->setOccupied({{-.5F, -4, -4}, {.5F, 4, 4}}, true);
    compare(volume, path, NavigationReplanLevel::failed);
}
} // namespace
int main(int argc, char** argv) {
    try {
        std::ofstream evidence;
        if (argc > 1) {
            evidence.open(argv[1]);
            check(static_cast<bool>(evidence), "evidence file");
            evidence << std::setprecision(9)
                     << "level,route,x,y,z,elapsed_ms,searched_nodes,reused_points\n";
        }
        run(argc > 1 ? &evidence : nullptr);
        std::cout << "Repair API contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
