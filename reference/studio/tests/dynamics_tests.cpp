#include <rgn/engine/registry/navigation_motion_model_registry.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_traffic_arbitration.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/coordination/navigation_formation.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <thread>

#include <nlohmann/json.hpp>
#include <rgn_editor/actors/behavior/behavior.h>
#include <rgn_editor/actors/dynamics.h>
#include <rgn_editor/framework/io/json_file.h>
#include <rgn_editor/jobs/scene_job.h>
#include <rgn_editor/jobs/scene_preparation.h>
#include <rgn_editor/reporting/report_io.h>
#include <rgn_editor/reporting/run_report.h>
#include <rgn_editor/runner.h>
#include <rgn_editor/scene/document.h>
#include <rgn_editor/scene/scene_io.h>
#include <rgn_editor/scene/scene_json.h>

#include "assertions.h"
#include "serialization/dynamics_json.h"
namespace {
using namespace rgn_editor;
using namespace rgn;
using editor_tests::require;
class LiftModel final : public INavigationMotionModel {
public:
    mutable std::size_t calls{};
    bool invalid{}, escape{}, crossing{};
    std::string_view name() const noexcept override {
        return "test-lift";
    }
    bool valid() const noexcept override {
        return true;
    }
    NavigationMotionStep step(const NavigationMotionState& state,
                              const NavigationMotionControl& c,
                              const NavigationMotionEnvironment&,
                              float dt) const override {
        ++calls;
        NavigationMotionStep out;
        out.state = state;
        out.state.linearVelocity = {c.throttle * 3, c.steering * 3, c.lift * 3};
        out.state.transform.translation += out.state.linearVelocity * dt;
        if (invalid)
            out.state.transform.forward = {};
        if (escape)
            out.state.transform.translation = {1000, 1000, 1000};
        if (crossing)
            out.state.transform.translation.x = -4;
        return out;
    }
};
Document scene(const std::filesystem::path& source, DynamicsKind kind, bool reverse = false) {
    auto document = loadDocument(source);
    document.inspection.capacity(2048);
    auto& actor = document.actors.front();
    actor.start = reverse ? Vec3{8, 0, 0} : Vec3{-8, 0, 0};
    actor.goal = actor.start * -1;
    actor.profile.maximumSpeed = 3;
    actor.query = ActorDefinition{}.query;
    actor.dynamics.kind = kind;
    actor.dynamics.forward = reverse ? Vec3{-1, 0, 0} : Vec3{1, 0, 0};
    return document;
}
void requireModelReceipt(const DynamicsFrame& frame) {
    require(frame.receipt && frame.receipt->origin == NavigationDrivenStepOrigin::model
                && !frame.receipt->constraint,
            "ordinary native model producer is retained with its timeline body without an invented "
            "stamp");
}
void receiptJson() {
    DynamicsFrame frame;
    require(!dynamicsFrameJson(frame).contains("step_receipt"),
            "old frame JSON has no invented receipt");
    std::size_t variants{};
    for (const auto origin : {NavigationDrivenStepOrigin::model,
                              NavigationDrivenStepOrigin::hostParking,
                              NavigationDrivenStepOrigin::reservedHold,
                              NavigationDrivenStepOrigin::actionPrediction,
                              NavigationDrivenStepOrigin::observedActionAcknowledgement})
        for (const bool stamped : {false, true}) {
            frame.receipt = NavigationDrivenStepReceipt{origin, std::nullopt};
            if (stamped)
                frame.receipt->constraint = TrajectoryConstraintStamp{
                    navigation_domains::volume, std::numeric_limits<std::uint64_t>::max(), 71};
            const auto json = dynamicsFrameJson(frame);
            const auto& receipt = json.at("step_receipt");
            require(receipt.at("origin") == static_cast<unsigned>(origin),
                    "JSON preserves native origin identity");
            const auto& stamp = receipt.at("constraint");
            require(stamp.is_null() != stamped, "JSON preserves optional certificate absence");
            if (stamped)
                require(stamp.at("domain") == navigation_domains::volume.value()
                            && stamp.at("source") == std::numeric_limits<std::uint64_t>::max()
                            && stamp.at("revision") == 71,
                        "JSON preserves all unsigned stamp identities");
            ++variants;
        }
    std::cout << "Studio_receipt_json variants=" << variants << " legacy_absence=1\n";
}
void fitting() {
    ActorDynamics config;
    config.kind = DynamicsKind::vehicle;
    NavigationMotionState state;
    GroundVehicleMotionModel vehicle(config.vehicle);
    const auto fitted = driveMotionModel(
        vehicle, config.driver, config.environment, state, {}, {3, 0, 0}, Runner::timeStep);
    const auto actual = vehicle.step(state, fitted.control, config.environment, Runner::timeStep);
    require(fitted.motion.state.transform == actual.state.transform
                && fitted.motion.state.linearVelocity == actual.state.linearVelocity,
            "driver must publish the native integrated state, never desired velocity");
    const auto gentle = driveMotionModel(
        vehicle, config.driver, config.environment, state, {}, {.003F, 0, 0}, Runner::timeStep);
    require(gentle.control.throttle > 0 && gentle.motion.state.linearVelocity.x > 0,
            "actuator dead zone must not swallow a small positive tracking command");
    require(fitted.control.throttle > 0 && fitted.motion.state.linearVelocity.x > 0
                && fitted.motion.state.linearVelocity.x < 3,
            "vehicle must accelerate progressively");
    require(fitted.modelSteps
                <= (std::size_t{2} + 63 * static_cast<std::size_t>(config.driver.sweeps))
                           * (static_cast<std::size_t>(config.driver.predictionSteps) + 1)
                       + 1,
            "model calls must stay within the configured bound");
    config.kind = DynamicsKind::sixDof;
    config.sixDof.mass = 10;
    config.sixDof.maximumLift = 1000;
    config.environment.gravity = {};
    config.environment.fluidDensity = 0;
    SixDofMotionModel flight(config.sixDof);
    const auto lifted = driveMotionModel(
        flight, config.driver, config.environment, state, {}, {0, 0, 2}, Runner::timeStep);
    require(lifted.control.lift > 0 && lifted.motion.state.linearVelocity.z > 0,
            "six-dof must use native lift controls to move vertically");
    require(lifted.motion.state.transform
                == flight.step(state, lifted.control, config.environment, Runner::timeStep)
                       .state.transform,
            "six-dof adapter must preserve exact native pose");
    LiftModel custom;
    config.kind = DynamicsKind::registered;
    config.modelName = "custom";
    const auto command = driveMotionModel(
        custom, config.driver, config.environment, state, {}, {1, -1, 2}, Runner::timeStep);
    require((command.motion.state.linearVelocity - Vec3{1, -1, 2}).length() < .01F,
            "same actuator fitter must consume an independently implemented model");
    custom.invalid = true;
    bool rejected = false;
    try {
        static_cast<void>(driveMotionModel(
            custom, config.driver, config.environment, state, {}, {}, Runner::timeStep));
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "invalid custom model output must not be published");
}
void reservedContracts(const std::filesystem::path& source,
                       const std::filesystem::path& output,
                       bool formation = false) {
    std::filesystem::create_directories(output);
    for (bool flight : {false, true}) {
        for (bool reverse : {false, true}) {
            auto document =
                scene(source, flight ? DynamicsKind::sixDof : DynamicsKind::vehicle, reverse);
            auto& actor = document.actors.front();
            if (flight) {
                actor.navigationDomain = navigation_domains::volume;
                static_cast<void>(actor.profile.domains.allow(navigation_domains::volume));
                actor.start = {.5F, .5F, reverse ? 5.5F : 3.5F};
                actor.goal = {.5F, .5F, reverse ? 3.5F : 5.5F};
                actor.dynamics.environment.gravity = {};
                actor.dynamics.environment.fluidDensity = 0;
                actor.dynamics.sixDof.maximumControlTorque = {};
                actor.dynamics.sixDof.stallSpeed = 0;
            }
            if (formation) {
                document.formation.enabled = true;
                document.formation.settings.layout(NavigationFormationShape::custom);
                document.formation.slots = {{1, actor.goal, 4}};
            }
            document.reservationsEnabled = true;
            document.trafficEnabled = true;
            document.reservationRecovery.steps(3600).hold(2).delay().orders(2);
            Runner runner;
            require(runner.rebuild(document) && !runner.report().failed(),
                    "model reservations must build");
            for (int i = 0; i < 30; ++i)
                require(runner.step(document), "initial reserved physical steps");
            require(runner.reconsiderReservedTraffic(document, true)
                        && runner.finishReservedTraffic(document, true),
                    "model traffic worker must complete");
            require(runner.actors()[0].trafficResult.decision
                            != NavigationTrafficDecision::unsupported
                        && runner.actors()[0].trafficResult.status == PathStatus::success,
                    "model traffic comparison must forecast both physical schedules");
            const auto before = runner.actors()[0].dynamics;
            const auto observation = runner.continuation();
            require(observation.has_value(),
                    "model continuation must retain complete observations");
            auto blocked = document.snapshot();
            blocked.addBox(before.motion.state.transform.translation + Vec3{0, 0, .9F}, {2, 2, 2});
            require(!runner.rebuild(blocked, &*observation)
                        && runner.actors()[0].dynamics.motion.state.transform
                               == before.motion.state.transform,
                    "overlapping edit must preserve the live model and schedule");
            document.addBox({0, 8, 1}, {2, 2, 2});
            require(runner.rebuild(document, &*observation) && !runner.report().failed(),
                    "model reservations must rebuild from moving observations");
            require(runner.actors()[0].dynamics.motion.state.transform
                            == before.motion.state.transform
                        && runner.actors()[0].dynamics.motion.state.linearVelocity
                               == before.motion.state.linearVelocity
                        && runner.actors()[0].dynamics.motion.state.angularVelocity
                               == before.motion.state.angularVelocity
                        && runner.actors()[0].dynamics.motion.state.gear == before.motion.state.gear
                        && runner.actors()[0].dynamics.control.throttle == before.control.throttle,
                    "continuation cannot reset orientation, momentum, gear or previous controls");
            runner.requestReservationRecovery(true);
            require(runner.step(document), "model group braking admission");
            for (int i = 0; i < 300; ++i)
                require(runner.step(document), "model braking execution");
            runner.requestReservationRecovery();
            for (int i = 0; i < 3600 && !runner.actors()[0].arrived; ++i)
                require(runner.step(document), "model reserved execution after recovery");
            const auto stem = std::string("reserved-") + (flight ? "flight-" : "vehicle-")
                              + (reverse ? "reverse" : "forward");
            saveDocument(document, output / (stem + "-scene.json"));
            saveRunReport(document, runner, output / (stem + ".json"), true);
            require(runner.actors()[0].arrived && !runner.report().failed(),
                    "reserved physical arrival");
        }
    }
    if (formation)
        return;
    auto document = scene(source, DynamicsKind::vehicle);
    document.actors.push_back(document.actors.front());
    document.actors[1].start = {0, -8, 0};
    document.actors[1].goal = {0, 8, 0};
    document.actors[1].dynamics.forward = {0, 1, 0};
    document.reservationsEnabled = true;
    document.reservationDelaySteps = 600;
    document.reservationRecovery.steps(3600).hold(2).delay().orders(2);
    Runner runner;
    require(runner.rebuild(document) && !runner.report().failed(), "crossing vehicles admission");
    saveRunReport(document, runner, output / "reserved-crossing-initial.json", true);
    for (int i = 0; i < 3600 && runner.report().navigation() != RunVerdict::succeeded; ++i)
        require(runner.step(document), "crossing vehicles must execute their schedules");
    saveDocument(document, output / "reserved-crossing-scene.json");
    saveRunReport(document, runner, output / "reserved-crossing.json", true);
    require(runner.report().navigation() == RunVerdict::succeeded && !runner.report().failed(),
            "crossing physical vehicles must both arrive");
}
void ordinaryModelTraffic(const std::filesystem::path& source) {
    for (const auto kind : {DynamicsKind::vehicle, DynamicsKind::sixDof}) {
        auto document = scene(source, kind);
        auto& actor = document.actors.front();
        if (kind == DynamicsKind::sixDof) {
            actor.navigationDomain = navigation_domains::volume;
            static_cast<void>(actor.profile.domains.allow(navigation_domains::volume));
            actor.start = {.5F, .5F, 3.5F};
            actor.goal = {.5F, .5F, 5.5F};
            actor.dynamics.environment.gravity = {};
            actor.dynamics.environment.fluidDensity = 0;
            actor.dynamics.sixDof.maximumControlTorque = {};
            actor.dynamics.sixDof.stallSpeed = 0;
        }
        document.trafficEnabled = true;
        actor.traffic.automatic().interval(.1).cooldown(0).prediction(Runner::timeStep, 3600);
        Runner runner;
        require(runner.rebuild(document) && !runner.report().failed(), "model traffic scene");
        for (int i = 0; i < 30; ++i)
            require(runner.step(document), "model traffic preserves execution");
        const auto& observed = runner.actors().front();
        std::cout << "traffic model=" << static_cast<int>(kind)
                  << " checks=" << observed.trafficChecks
                  << " status=" << static_cast<int>(observed.trafficResult.status)
                  << " decision=" << static_cast<int>(observed.trafficResult.decision)
                  << " steps=" << observed.trafficResult.forecastSteps << "\n";
        require(observed.trafficChecks > 0 && observed.trafficResult.status == PathStatus::success
                    && (observed.trafficResult.decision == NavigationTrafficDecision::retained
                        || observed.trafficResult.decision == NavigationTrafficDecision::replaced),
                "ordinary model traffic uses physical forecasts");
    }
}
void runnerContracts(const std::filesystem::path& source, const std::filesystem::path& output) {
    for (bool reverse : {false, true}) {
        auto document = scene(source, DynamicsKind::vehicle, reverse);
        document.actors[0].capabilities.climb = true;
        document.actors[0].capabilities.ladder = true;
        Runner runner;
        require(runner.rebuild(document), "vehicle scene must build");
        for (int i = 0; i < 3600 && !runner.actors()[0].arrived; ++i) {
            if (!runner.step(document))
                break;
        }
        saveRunReport(document,
                      runner,
                      output / (reverse ? "vehicle-reverse.json" : "vehicle-forward.json"),
                      true);
        require(!runner.report().failed() && runner.actors()[0].arrived,
                "native vehicle must complete a feasible flat route in both directions");
        const auto& history = runner.timeline().frames();
        require(history.size() > 2 && history[1].actors[0].dynamics.has_value(),
                "timeline must retain model state and actuator controls");
        requireModelReceipt(*history[1].actors[0].dynamics);
        const auto saved = history[1].actors[0].dynamics->motion.state.transform;
        require(runner.reset(document) && saved.translation != runner.actors()[0].position,
                "reset must not rewrite captured native poses");
    }
    for (bool reverse : {false, true}) {
        auto document = scene(source, DynamicsKind::sixDof);
        auto& actor = document.actors.front();
        actor.navigationDomain = navigation_domains::volume;
        static_cast<void>(actor.profile.domains.allow(navigation_domains::volume));
        actor.start = {.5F, .5F, reverse ? 5.5F : 3.5F};
        actor.goal = {.5F, .5F, reverse ? 3.5F : 5.5F};
        actor.dynamics.environment.gravity = {};
        actor.dynamics.environment.fluidDensity = 0;
        actor.dynamics.sixDof.maximumControlTorque = {};
        actor.dynamics.sixDof.stallSpeed = 0;
        Runner runner;
        require(runner.rebuild(document), "six-dof volume scene must build");
        for (int i = 0; i < 3600 && !runner.actors()[0].arrived; ++i)
            if (!runner.step(document))
                break;
        saveRunReport(
            document, runner, output / (reverse ? "flight-down.json" : "flight-up.json"), true);
        require(!runner.report().failed() && runner.actors()[0].arrived,
                "six-dof lift controls must complete vertical volume routes in both directions");
    }
    auto document = scene(source, DynamicsKind::registered);
    document.actors[0].dynamics.modelName = "custom";
    auto registry = std::make_shared<NavigationMotionModelRegistry>();
    Runner runner(registry);
    require(runner.rebuild(document) && runner.report().failed()
                && runner.report().agents[0].failure->code.name() == "dynamics_unavailable",
            "unregistered model must fail explicitly instead of falling back to kinematics");
    auto model = std::make_shared<LiftModel>();
    const auto id = NavigationMotionModelId::fromName("custom");
    require(registry->registerModel(id, model) && runner.reset(document),
            "host model must resolve");
    require(registry->unregisterModel(id) && runner.step(document) && model->calls > 0,
            "active run must retain a model after registry removal");
    const auto old = runner.actors()[0].position;
    model->escape = true;
    require(!runner.step(document) && runner.actors()[0].position == old
                && runner.report().agents[0].failure->code.name() == "support_exit",
            "out-of-support dynamics must reject the frame before publishing any pose");
    saveRunReport(document, runner, output / "rejected-motion.json", true);
    model->escape = false;
    model->invalid = true;
    require(registry->registerModel(id, model) && runner.reset(document),
            "invalid output fixture setup");
    require(!runner.step(document)
                && runner.report().agents[0].failure->code.name() == "dynamics_step_failed",
            "invalid model output must reach the report");
    model->invalid = false;
    SceneJob job;
    require(job.build(document, registry), "job must accept retained registry");
    std::optional<PreparedScene> prepared;
    for (int i = 0; i < 1000 && !prepared; ++i) {
        prepared = job.poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    require(prepared && prepared->runner && prepared->runner->motionModels() == registry
                && prepared->runner->step(document),
            "GUI background build must retain host registrations");
}
void collision(const std::filesystem::path& source) {
    auto document = scene(source, DynamicsKind::kinematic);
    auto moving = document.actors.front();
    moving.dynamics.kind = DynamicsKind::registered;
    moving.dynamics.modelName = "crossing";
    document.actors[0].start.y = document.actors[0].goal.y = 4;
    document.actors.push_back(moving);
    auto idle = document.actors.front();
    idle.behavior.kind = BehaviorKind::idle;
    idle.start = {-6, 0, .1F};
    document.actors.push_back(idle);
    Runner runner;
    auto model = std::make_shared<LiftModel>();
    model->crossing = true;
    require(
        runner.motionModels()->registerModel(NavigationMotionModelId::fromName("crossing"), model)
            && runner.rebuild(document) && !runner.report().failed(),
        "mixed collision fixture builds");
    const auto first = runner.actors()[0].position, second = runner.actors()[1].position;
    require(!runner.step(document) && runner.report().agents[1].failure
                && runner.report().agents[1].failure->code.name() == "actor_collision"
                && runner.actors()[0].position == first && runner.actors()[1].position == second,
            "mixed actor sweep must reject the entire frame before any position is committed");
}
void rejectActions(const std::filesystem::path& source) {
    auto document = loadDocument(source);
    document.inspection.capacity(2048);
    for (auto& actor : document.actors)
        actor.dynamics.kind = DynamicsKind::vehicle;
    Runner runner;
    require(runner.rebuild(document) && runner.report().agents[0].failure
                && runner.report().agents[0].failure->code.name() == "dynamics_action_unsupported",
            "native vehicle must refuse an action rail instead of teleporting over a jump");
}
void persistence(const std::filesystem::path& source, const std::filesystem::path& output) {
    auto document = scene(source, DynamicsKind::sixDof);
    auto& c = document.actors[0].dynamics;
    c.actionMotion = true;
    c.sixDof.mass = 37;
    c.sixDof.inertia = {3, 4, 5};
    c.sixDof.maximumControlTorque = {11, 12, 13};
    c.vehicle.gearRatios = {5, 3, 2};
    c.environment.gravity = {0, 0, -4};
    c.modelName = "future.model";
    c.driver.predictionSteps = 7;
    c.driver.sweeps = 3;
    c.driver.orientationWeight = .7;
    c.driver.angularVelocityWeight = .08;
    const auto file = output / "settings.json";
    saveDocument(document, file);
    require(documentJson(loadDocument(file)) == documentJson(document),
            "all dynamics settings must survive a scene round trip without host pointers");
    require(loadDocument(source).actors[0].dynamics.kind == DynamicsKind::kinematic,
            "legacy scenes must retain their original kinematic executor");
    auto malformed = documentJson(document);
    malformed["actors"][0]["dynamics"]["kind"] = 99;
    writeJson(malformed, file);
    bool rejected = false;
    try {
        static_cast<void>(loadDocument(file));
    } catch (const std::exception&) {
        rejected = true;
    }
    require(rejected, "unsupported persisted models must not silently change execution");
    malformed = documentJson(document);
    malformed["actors"][0]["dynamics"]["forward"] = {1, 0, 0, 0};
    writeJson(malformed, file);
    rejected = false;
    try {
        static_cast<void>(loadDocument(file));
    } catch (const std::exception&) {
        rejected = true;
    }
    require(rejected, "persisted orientation must not silently discard extra components");
}
} // namespace
int main(int argc, char** argv) {
    if (argc != 4)
        return 2;
    try {
        const std::filesystem::path output = argv[2];
        std::filesystem::create_directories(output);
        receiptJson();
        fitting();
        collision(argv[1]);
        rejectActions(argv[3]);
        persistence(argv[1], output);
        runnerContracts(argv[1], output);
        ordinaryModelTraffic(argv[1]);
        reservedContracts(argv[1], output);
        reservedContracts(argv[1], output / "formations", true);
        std::cout << "dynamics contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
