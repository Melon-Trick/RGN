#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_strategy.h>
#include <rgn/planning/core/query_options.h>

#include <atomic>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

#include <nlohmann/json.hpp>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/view/view_options.h>

#include "assertions.h"
#include "behavior_contracts.h"
#include "object_contracts.h"
#include "region_surface_contracts.h"

using editor_tests::require;
int main(int argc, char* argv[]) {
    try {
        rgn_editor::Document document;
        document.procedural.terrain.amplitude = 0;
        document.generate();
        auto hit = document.pick({0, 0, 20}, {0, 0, -1});
        require(hit && hit->z == 0, "terrain picking");
        document.sculpt({}, 3, 2);
        hit = document.pick({0, 0, 20}, {0, 0, -1});
        require(hit && hit->z > 1.9F, "sculpt must modify geometry");
        require(document.undo(), "undo");
        require(document.pick({0, 0, 20}, {0, 0, -1})->z == 0, "undo restores geometry");
        const auto originalTriangles = document.triangles.size();
        document.addBox({0, 0, 2}, {4, 4, 4});
        require(document.triangles.size() == originalTriangles + 12
                    && document.pick({0, 0, 20}, {0, 0, -1})->z == 4,
                "box construction must create the shared solid geometry");
        require(document.undo(), "box undo");
        const rgn_editor::Aabb imported{{-20, -20, -2}, {20, 20, 15}};
        document.importedBounds = imported;
        document.sculpt({}, 2, 1);
        require(document.undo() && document.bounds().max == imported.max,
                "undo restores imported build bounds");
        document.importedBounds.reset();
        const auto path = std::filesystem::temp_directory_path()
                          / std::filesystem::path(u8"rgn-éditeur-场景.json");
        document.view.visible.fill(false);
        document.view.selectedActorOnly = false;
        rgn_editor::saveDocument(document, path);
        auto restored = rgn_editor::loadDocument(path);
        for (unsigned mode = 0; mode <= 11; ++mode) {
            auto configured = document;
            configured.actors.front().controller.motionPlan.smoothing.mode =
                static_cast<rgn::SmoothingMode>(mode);
            configured.actors.front().controller.predictionSteps(mode);
            rgn_editor::saveDocument(configured, path);
            require(
                rgn_editor::loadDocument(path).actors.front().controller.motionPlan.smoothing.mode
                    == configured.actors.front().controller.motionPlan.smoothing.mode,
                "smoothing pipeline scene roundtrip");
            require(rgn_editor::loadDocument(path).actors.front().controller.maximumPredictionSteps
                        == mode,
                    "physical prediction budget scene roundtrip, including disabled");
        }
        for (const auto mode :
             {rgn::MovementPredictionMode::tracking, rgn::MovementPredictionMode::brakingPrefix}) {
            auto configured = document;
            configured.actors.front().controller.prediction(mode);
            rgn_editor::saveDocument(configured, path);
            require(rgn_editor::loadDocument(path).actors.front().controller.predictionMode == mode,
                    "ordinary prediction mode survives scene persistence");
        }
        for (const auto algorithm : {rgn::AvoidanceForecastAlgorithm::destination,
                                     rgn::AvoidanceForecastAlgorithm::stopping}) {
            auto configured = document;
            configured.avoidanceIntents.settings.forecast(algorithm);
            rgn_editor::saveDocument(configured, path);
            require(rgn_editor::loadDocument(path).avoidanceIntents.settings.forecastAlgorithm
                        == algorithm,
                    "forecast algorithm survives the same scene codec used by reports");
        }
        rgn_editor::saveDocument(document, path);
        require(restored.triangles.size() == document.triangles.size()
                    && restored.view.visible == document.view.visible
                    && !restored.view.selectedActorOnly,
                "scene roundtrip");
        auto custom = document;
        custom.actors.front().controller.motionPlan.smoothing.strategy =
            std::make_shared<rgn::SmoothingStrategy>([](const auto&, auto) { return true; });
        bool refused = false;
        try {
            rgn_editor::saveDocument(custom, path);
        } catch (const std::runtime_error&) {
            refused = true;
        }
        require(refused
                    && rgn_editor::loadDocument(path).triangles.size() == document.triangles.size(),
                "host smoother must not be silently dropped or overwrite a saved scene");
        auto policies = document;
        auto& query = policies.actors.front().query;
        query.search.heuristic = rgn::Heuristic::manhattan;
        query.search.heuristicWeight = 1.25F;
        query.search.connectivity = 6;
        query.trajectory.maximumSpeed = 7;
        query.trajectory.maximumLateralAcceleration = 4;
        query.hierarchy.enabled = false;
        query.hierarchy.minimumDistanceVoxels = 71;
        query.hierarchy.maximumExpandedNodes = 809;
        query.kinematic.initialDirection = {0, 1, 0};
        query.kinematic.goalDirection = {0, -1, 0};
        query.kinematic.minimumTurningRadius = .75F;
        query.kinematic.maximumTurnRadiansPerStep = .8F;
        query.kinematic.maximumPitchRadians = .6F;
        query.kinematic.verticalMovementCostMultiplier = 1.7F;
        query.kinematic.allowReverse = true;
        query.kinematic.reverseCostMultiplier = 2.2F;
        query.kinematic.requireGoalDirection = true;
        query.kinematic.goalDirectionToleranceRadians = .4F;
        rgn_editor::saveDocument(policies, path);
        require(rgn_editor::loadDocument(path).actors.front().query.pathPolicy()
                    == query.pathPolicy(),
                "complete query policy must survive scene persistence");
        query.execution.cancellationFlag = std::make_shared<std::atomic_bool>(false);
        refused = false;
        try {
            rgn_editor::saveDocument(policies, path);
        } catch (const std::runtime_error&) {
            refused = true;
        }
        require(refused
                    && rgn_editor::loadDocument(path).actors.front().query.pathPolicy()
                           == query.pathPolicy(),
                "session query controls must not be dropped or overwrite a scene");
        nlohmann::json injected;
        {
            std::ifstream input(path);
            input >> injected;
        }
        injected["actors"][0]["query"]["policies"] = {{"generic", "unregistered-callback"}};
        {
            std::ofstream output(path);
            output << injected;
        }
        refused = false;
        try {
            static_cast<void>(rgn_editor::loadDocument(path));
        } catch (const std::runtime_error&) {
            refused = true;
        }
        require(refused, "serialized executable query policies must be refused");
        std::filesystem::remove(path);
        rgn_editor::Runner runner;
        require(runner.rebuild(document), "ground build");
        require(runner.actors().front().runnable, "native motion plan executable");
        const auto start = runner.actors().front().position;
        for (int i = 0; i < 120; ++i)
            require(runner.step(document), "runner step");
        require((runner.actors().front().position - start).length() > 1,
                "native controller must move actor");
        require(runner.reset(document) && runner.seconds == 0
                    && runner.actors().front().position == start,
                "reset");
        ++document.revision;
        require(!runner.step(document), "stale scene cannot execute");
        document.actors.front().start = {-12, -1, 0};
        document.actors.front().goal = {12, 1, 0};
        auto other = document.actors.front();
        other.name = "Other";
        other.start = {12, -1, 0};
        other.goal = {-12, 1, 0};
        document.actors.push_back(other);
        require(runner.rebuild(document), "multi-agent rebuild");
        for (int i = 0; i < 1200; ++i)
            require(runner.step(document), "multi-agent native step");
        std::cout << "Crowd separation=" << runner.minimumSeparation
                  << " blocked=" << runner.blockedSteps << '\n';
        for (const auto& actor : runner.actors())
            std::cout << actor.position.x << ',' << actor.position.y << ',' << actor.position.z
                      << " " << actor.status << " velocity=" << actor.velocity.length()
                      << " preferred=" << actor.preferred.length()
                      << " no_progress=" << actor.controller.progress().secondsWithoutProgress
                      << " goal=" << actor.route.path.points.back().position.x << ','
                      << actor.route.path.points.back().position.y << '\n';
        require(runner.minimumSeparation >= -.001F, "actors overlap during avoidance");
        for (const auto& actor : runner.actors())
            require(actor.arrived || actor.status == "Bloque : progression nulle",
                    "arrival or symmetric ORCA deadlock must be exposed explicitly");
        document.actors.pop_back();
        ++document.revision;
        require(runner.rebuild(document), "single actor rebuild");
        for (int i = 0; i < 1200; ++i)
            require(runner.step(document), "single actor arrival step");
        require(runner.actors().front().arrived,
                "unobstructed actor must reach its native destination");
        if (argc > 1) {
            auto importedPath = path;
            importedPath.replace_extension(".obj");
            std::filesystem::copy_file(
                argv[1], importedPath, std::filesystem::copy_options::overwrite_existing);
            auto external = rgn_editor::loadDocument(importedPath);
            std::filesystem::remove(importedPath);
            require(external.triangles.size() == 10133, "external Recast OBJ must remain intact");
            require(runner.rebuild(external), "external scene build");
            editor_tests::regionContracts(runner);
        }
        if (argc > 2) {
            auto importedPath = path;
            importedPath.replace_extension(".json");
            std::filesystem::copy_file(
                argv[2], importedPath, std::filesystem::copy_options::overwrite_existing);
            auto imported = rgn_editor::loadDocument(importedPath);
            std::filesystem::remove(importedPath);
            require(imported.triangles.size() == 2
                        && imported.actors.front().start == rgn_editor::Vec3{-8, -8, 2},
                    "imported scene geometry and start");
            require(imported.triangles.front().normal().z > 0 && imported.bounds().max.z == 8,
                    "imported scene winding and bounds");
            require(runner.rebuild(imported), "imported scene geometry build");
        }
        if (argc > 3) {
            const std::filesystem::path output = argv[3];
            std::filesystem::create_directories(output);
            editor_tests::objectContracts(output);
            editor_tests::regionSurfaceContracts(output);
            editor_tests::behaviorContracts(output);
            if (argc > 1) {
                auto regions = rgn_editor::loadDocument(argv[1]);
                regions.view.applyPreset(rgn_editor::ViewPreset::regions);
                regions.view.visible[static_cast<std::size_t>(rgn_editor::Layer::terrain)] = false;
                rgn_editor::saveDocument(regions, output / "recast-regions.json");
            }
            rgn_editor::Document edited;
            edited.procedural.terrain.amplitude = 0;
            edited.generate();
            edited.sculpt({-4, -4, 0}, 8, 3);
            edited.addBox({1, 0, 2}, {2, 15, 4});
            rgn_editor::saveDocument(edited, output / "edited-terrain.json");
            document.actors.push_back(other);
            document.view = rgn_editor::ViewOptions{};
            rgn_editor::saveDocument(document, output / "avoidance-crossing.json");
        }
        if (argc <= 3) {
            editor_tests::objectContracts();
            editor_tests::regionSurfaceContracts();
            editor_tests::behaviorContracts();
        }
        std::cout << "Editor contracts passed\n";
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
