#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_domain_route.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <rgn_editor/action_trajectory.h>
#include <rgn_editor/actors/actions/settings.h>
#include <rgn_editor/actors/definition.h>
#include <rgn_editor/actors/serialization/actor_codec.h>
#include <rgn_editor/body_audit.h>
#include <rgn_editor/geometry/scene_object.h>
#include <rgn_editor/reporting/run_failure_code.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "action_contracts.h"
#include "assertions.h"

namespace {
using namespace rgn_editor;
using editor_tests::require;
void persistence(const std::filesystem::path& output) {
    ActorDefinition actor;
    require(actor.actionSettings == ActorActionSettings{} && actor.actionSettings.valid(),
            "schema defaults valid");
    require(actor.actionSettings.timeoutSeconds == 600
                && actor.actionSettings.gravityAcceleration == 9.80665F
                && actor.actionSettings.sampleSeconds == 1.F / 120.F
                && actor.actionSettings.maximumActionPoints == 14401
                && actor.actionSettings.maximumPlanPoints == 64000
                && actor.actionSettings.upperEdgeClearance == .1F,
            "legacy action defaults preserved without consumer literals");
    for (const auto member : {&ActorActionSettings::timeoutSeconds,
                              &ActorActionSettings::gravityAcceleration,
                              &ActorActionSettings::sampleSeconds})
        for (float invalid : {0.F,
                              -1.F,
                              std::numeric_limits<float>::infinity(),
                              std::numeric_limits<float>::quiet_NaN()}) {
            ActorActionSettings settings;
            settings.*member = invalid;
            require(!settings.valid(), "nonpositive or nonfinite action setting refused");
        }
    for (float invalid :
         {-1.F, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        ActorActionSettings settings;
        settings.upperEdgeClearance = invalid;
        require(!settings.valid(), "nonfinite or negative clearance refused");
    }
    actor.actionSettings = {7, 4, .02F, 2000, 5000, .3F};
    actor.controller.waypointTolerance = .4F;
    const auto encoded = actorDefinitionsJson({actor});
    const auto decoded = actorFromJson(encoded.front(), false);
    require(decoded.actionSettings == actor.actionSettings
                && decoded.controller.waypointTolerance == .4F,
            "all action choices round trip with the owning controller");
    auto legacy = encoded.front();
    legacy.erase("action_settings");
    require(actorFromJson(legacy, false).actionSettings == ActorActionSettings{},
            "omission materializes schema defaults");
    for (const auto* key : {"maximum_action_points", "maximum_plan_points"})
        for (const auto& value : {nlohmann::json(-1), nlohmann::json(.5), nlohmann::json(true)}) {
            auto bad = encoded.front();
            bad["action_settings"][key] = value;
            bool refused = false;
            try {
                static_cast<void>(actorFromJson(bad, false));
            } catch (const std::exception&) {
                refused = true;
            }
            require(refused, "point budgets reject signed wrap, fractions and booleans");
        }
    auto scene = editor_tests::ladderScene(ObjectTraversal::ladder);
    scene.actors = {actor};
    auto saved = documentJson(scene);
    require(saved.at("editor_schema") == 11, "new reader boundary is explicit");
    std::filesystem::create_directories(output);
    saveDocument(scene, output / "schema11.json");
    require(loadDocument(output / "schema11.json").actors.front().actionSettings
                == actor.actionSettings,
            "scene reader preserves action choices");
    saved["editor_schema"] = 10;
    saved["actors"][0].erase("action_settings");
    {
        std::ofstream file(output / "schema10.json");
        file << saved.dump();
    }
    require(loadDocument(output / "schema10.json").actors.front().actionSettings
                == ActorActionSettings{},
            "schema ten migration preserves omitted defaults");
    std::cout << "action_settings_defaults=6 roundtrip=6 legacy=1 invalid_counts=6 schema=11\n";
}
std::optional<ActionTrajectory> arc(ActorDefinition actor, float scale, RunFailureKind& failure) {
    actor.capabilities.jump = actor.capabilities.drop = true;
    actor.capabilities.jumpRise = 2 * scale;
    actor.capabilities.jumpDistance = 4 * scale;
    actor.capabilities.fallDistance = 4 * scale;
    actor.capabilities.jumpSpeed = 6 * scale;
    const std::vector<rgn::Triangle> floor{{{-10, -10, -2}, {10, -10, -2}, {10, 10, -2}},
                                           {{-10, -10, -2}, {10, 10, -2}, {-10, 10, -2}}};
    BodyAudit collision(floor);
    rgn::TransitionTraversal action;
    action.providerLink = rgn::NavigationProviderLink{rgn::navigation_domains::ground, 1, 1};
    return ActionTrajectory::build(
        action, {-scale, 0, 1}, {scale, 0, 1}, actor.capabilities, actor, collision, failure);
}
void gravity() {
    for (float scale : {.5F, 1.F, 2.F})
        for (float acceleration : {4.F, 9.80665F, 20.F}) {
            ActorDefinition actor;
            actor.actionSettings.gravityAcceleration = acceleration;
            auto failure = RunFailureKind::unknown;
            const auto trajectory = arc(actor, scale, failure);
            require(trajectory.has_value(), "configured gravity prepares a native curve");
            const float expected = 2 * std::sqrt(4 * scale / acceleration);
            require(std::abs(trajectory->duration() - expected) < 1.e-5F
                        && std::abs(trajectory->position(trajectory->duration() / 2).z
                                    - (1 + 2 * scale))
                               < 1.e-4F,
                    "gravity changes duration while preserving requested rise");
        }
    std::cout << "action_settings_gravity=9\n";
}
void sampling() {
    for (float scale : {.5F, 1.F, 2.F}) {
        std::vector<rgn::Vec3> reference;
        for (float seconds : {.01F, .02F, .04F}) {
            ActorDefinition actor;
            actor.actionSettings.sampleSeconds = seconds;
            auto failure = RunFailureKind::unknown;
            const auto trajectory = arc(actor, scale, failure);
            require(trajectory.has_value(), "configured sampling prepares a native curve");
            const auto count =
                static_cast<std::size_t>(std::ceil(trajectory->duration() / seconds)) + 1;
            require(trajectory->samples().size() == count,
                    "public sampling interval controls every preflight point");
            std::vector<rgn::Vec3> positions;
            for (int i = 0; i <= 8; ++i)
                positions.push_back(
                    trajectory->position(trajectory->duration() * static_cast<float>(i) / 8));
            if (reference.empty())
                reference = positions;
            else
                require(reference == positions,
                        "preflight sampling cannot change native playback geometry");
            actor.actionSettings.maximumActionPoints = count - 1;
            require(!arc(actor, scale, failure) && failure == RunFailureKind::actionBudget,
                    "insufficient points refuse without fallback");
            actor.actionSettings.maximumActionPoints = count;
            require(arc(actor, scale, failure).has_value(),
                    "exact point boundary includes the initial sample");
        }
    }
    std::cout << "action_settings_sampling=9 budget_refusals=9 exact_points=9\n";
}
void planAndDeadline() {
    for (bool reverse : {false, true}) {
        auto scene = editor_tests::ladderScene(ObjectTraversal::ladder);
        if (reverse)
            std::swap(scene.actors.front().start, scene.actors.front().goal);
        scene.actors.front().actionSettings.maximumPlanPoints = 0;
        Runner budget;
        require(budget.rebuild(scene) && !budget.actors().front().runnable,
                "zero plan budget cannot publish an action route");
        require(
            budget.report().agents.front().failure
                && budget.report().agents.front().failure->code.is(RunFailureKind::actionBudget),
            "cumulative point refusal preserves its typed cause");
        scene.actors.front().actionSettings.maximumPlanPoints = 64000;
        for (std::size_t points : {0U, 1U, 4U}) {
            scene.actors.front().actionSettings.maximumActionPoints = points;
            auto preflightScene = scene;
            const auto sourceName = scene.objects().back().name;
            auto inaccessible = scene.objects().back();
            inaccessible.name = "Secondary inaccessible access";
            inaccessible.traversalEntry = {1000, 1000, 0};
            preflightScene.addObject(inaccessible);
            Runner preflight;
            require(preflight.rebuild(preflightScene) && !preflight.actors().front().runnable
                        && preflight.report().agents.front().failure
                        && preflight.report().agents.front().failure->code.is(
                            RunFailureKind::actionBudget),
                    "authored preflight budget cannot masquerade as an unavailable route");
            require(preflight.actors().front().actions->message().find(sourceName)
                            != std::string::npos
                        && preflight.actors().front().actions->message().find(inaccessible.name)
                               == std::string::npos,
                    "later geometry refusal cannot overwrite the exhausted budget source");
        }
        scene.actors.front().actionSettings.maximumActionPoints = 14401;
        scene.actors.front().actionSettings.timeoutSeconds = .25F;
        Runner timed;
        require(timed.rebuild(scene), "short deadline is a valid user configuration");
        bool refused = false;
        for (int i = 0; i < 2400 && !refused; ++i) {
            const auto previous = timed.actors().front().observedMovement();
            if (!timed.step(scene)) {
                const auto& actor = timed.actors().front();
                require(actor.position == previous.position && actor.velocity == previous.velocity
                            && actor.acceleration == previous.acceleration,
                        "timeout cannot fabricate a physical stop");
                refused = timed.report().failed();
            }
        }
        require(refused, "configured native deadline terminates the action");
        scene.actors.front().actionSettings.timeoutSeconds = 20;
        Runner admitted;
        require(admitted.rebuild(scene) && editor_tests::completeActions(admitted, scene) > 0
                    && admitted.actors().front().arrived,
                "explicit sufficient deadline completes the same route");
    }
    std::cout << "action_settings_plan_refusals=2 authored_budget_refusals=6 deadline_refusals=2 "
                 "arrivals=2\n";
}
void toleranceAndClearance() {
    for (float tolerance : {.025F, .1F, .25F, .5F}) {
        auto scene = editor_tests::ladderScene(ObjectTraversal::ladder);
        scene.actors.front().controller.waypointTolerance = tolerance;
        Runner runner;
        require(runner.rebuild(scene) && editor_tests::completeActions(runner, scene) > 0
                    && runner.actors().front().arrived,
                "user waypoint tolerance remains executable without a hidden clamp");
    }
    float previous = -std::numeric_limits<float>::infinity();
    for (float clearance : {.1F, .2F, .3F}) {
        auto scene = editor_tests::ladderScene(ObjectTraversal::ladder);
        scene.actors.front().actionSettings.upperEdgeClearance = clearance;
        Runner runner;
        require(runner.rebuild(scene) && runner.actors().front().runnable,
                "clearance prepares the same authored link");
        float peak = -std::numeric_limits<float>::infinity();
        for (const auto& guide : runner.actors().front().actions->guides())
            for (const auto p : guide)
                peak = std::max(peak, p.z);
        require(peak > previous, "user edge clearance reaches the prepared guide");
        previous = peak;
    }
    std::cout << "action_settings_tolerance_arrivals=4 edge_clearance=3\n";
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "explicit output owner required");
        persistence(argv[1]);
        gravity();
        sampling();
        planAndDeadline();
        toleranceAndClearance();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
