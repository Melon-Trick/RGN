
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/plugins/plugin_geometry_conversion.h>
#include <rgn/engine/world/volume_registry.h>
#include <rgn/ffi/queries/path_handle.h>  // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_planner.h>
#include <rgn/planning/dynamic/navigation_dynamic_replanner.h>
#include <rgn/planning/dynamic/replan_setup.h>
#include <rgn/world/raycasting/navigation_raycaster.h>
#include <rgn/world/volume/volume.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <ratio>
#include <stdexcept>
#include <vector>
using namespace rgn;
namespace {
void check(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void compare(RgnNavigationVolume& volume,
             const Path& original,
             NavigationReplanLevel level,
             bool partial = true,
             std::ostream* evidence = nullptr,
             std::optional<Vec3> observedPosition = std::nullopt) {
    RgnNavigationPath path{original};
    RgnNavigationPathQuery query = RGN_NAVIGATION_PATH_QUERY_INIT;
    const Vec3 current = observedPosition.value_or(original.points.front().position);
    query.start = plugin_detail::convert(current);
    query.goal = plugin_detail::convert(original.points.back().position);
    RgnReplanSettings config = RGN_REPLAN_SETTINGS_INIT;
    config.enable_partial_replan = partial ? 1 : 0;
    auto settings = replanSettings([&](auto& setup) {
        setup.maximumValidatedSegments(64).maximumRepairCandidates(16).enablePartialReplan(partial);
    });
    const auto expected = NavigationDynamicReplanner{}.repair(
        *volume.value, original, current, original.points.back().position, {}, settings);
    check(expected.level == level, "fixture escalation");
    if (level == NavigationReplanLevel::localAvoidance)
        check(!expected.query.path.empty() && expected.query.path.points.front().position == current
                  && expected.query.path.points.back().position == original.points.back().position,
              "local repair preserves the observed start and original destination");
    RgnNavigationReplan* result{};
    const auto started = std::chrono::steady_clock::now();
    check(rgn_navigation_volume_repair(&volume, &path, &query, &config, &result) == 0,
          "repair ABI");
    const auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started)
            .count();
    RgnReplanInfo info{};
    info.struct_size = sizeof(info);
    info.struct_version = 1;
    check(rgn_navigation_replan_info(result, &info) == 0, "repair info");
    check(info.level == static_cast<uint32_t>(expected.level)
              && info.status == static_cast<uint32_t>(expected.query.status)
              && info.rejoin_point_index == expected.rejoinPointIndex
              && info.validated_segments == expected.validatedSegments
              && info.repair_candidates_evaluated == expected.repairCandidatesEvaluated
              && info.reused_path_points == expected.reusedPathPoints
              && info.searched_nodes == expected.searchedNodes,
          "complete counters and status parity");
    uint64_t size{};
    check(rgn_navigation_replan_message(result, nullptr, 0, &size) == 0, "message size");
    std::vector<char> message(static_cast<std::size_t>(size));
    check(rgn_navigation_replan_message(result, message.data(), size, &size) == 0
              && std::string(message.begin(), message.end()) == expected.query.message,
          "message parity");
    RgnNavigationPath* repaired{};
    check(rgn_navigation_replan_path(result, &repaired)
              == (expected.query.path.empty() ? RGN_NAVIGATION_NOT_READY : RGN_NAVIGATION_SUCCESS),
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
    rgn_navigation_replan_destroy(result);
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
        rgn_navigation_path_destroy(repaired);
    }
    check(path.value.points.size() == original.points.size(), "original unchanged");
    config.maximum_repair_candidates = 0;
    result = nullptr;
    check(rgn_navigation_volume_repair(&volume, &path, &query, &config, &result)
                  == RGN_NAVIGATION_INVALID_ARGUMENT
              && !result,
          "invalid budget refusal");
}
void run(std::ostream* evidence) {
    RgnNavigationVolume volume{Volume::empty({{-4, -4, -4}, {4, 4, 4}}, {.5F}).volume};
    Path path;
    path.points = {{{-3.5F, -2, 0}, volume.value->id()},
                   {{-1, -2, 0}, volume.value->id()},
                   {{1, -2, 0}, volume.value->id()},
                   {{3, -2, 0}, volume.value->id()},
                   {{3, 2, 0}, volume.value->id()}};
    path.volumeRevision = volume.value->revision();
    for (const auto axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}}) {
        for (const float sign : {-1.F, 1.F}) {
            for (const bool singleton : {false, true}) {
                Path tail;
                if (!singleton)
                    tail.points.push_back({axis * (-3.F * sign), volume.value->id()});
                const Vec3 goal = axis * (3.F * sign);
                tail.points.push_back({goal, volume.value->id()});
                compare(volume,
                        tail,
                        NavigationReplanLevel::localAvoidance,
                        true,
                        nullptr,
                        goal * 0.75F);
            }
        }
    }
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
