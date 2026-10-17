#include "physical_stationary_intent_tests.h"

#include <rgn/motion/avoidance/intents/intent_admission_policy.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <array>
#include <span>

#include "physical_intent_fixture.h"

namespace {
using namespace physical_intent_test;

void stationaryRecovery(float scale,
                        Vec3 axis,
                        AvoidanceForecastAlgorithm algorithm,
                        bool reversed,
                        bool budgetRefusal) {
    Fixture f;
    f.profile.radius *= scale;
    f.profile.height *= scale;
    f.profile.maximumSpeed *= scale;
    f.profile.maximumAcceleration *= scale;
    f.profile.maximumDeceleration *= scale;
    f.profile.maximumJerk *= scale;
    MovementControllerSettings tracking;
    tracking.waypointTolerance *= scale;
    tracking.arrivalTolerance *= scale;
    tracking.lookAheadDistance *= scale;
    tracking.slowdownDistance *= scale;
    tracking.progress.minimumProgressDistance *= scale;
    f.controller = MovementController(f.profile, tracking);
    Path path;
    path.points = {{{0, 0, 0}}, {{3 * scale, 0, 0}}};
    require(
        f.controller.setMotionPlan(MotionPlan::buildConstrained(path, f.support, f.profile.radius)),
        "scaled stationary recovery source");
    auto& active = f.runtime.agents[0];
    active.profile = intentKinematicProfile(f.profile);
    active.effectiveMaximumSpeed = f.profile.maximumSpeed;
    active.radius = active.clearanceRadius = f.profile.radius;
    if (budgetRefusal)
        active.state.velocity = {f.profile.maximumSpeed / 4, 0, 0};
    f.prefer();
    f.runtime.count = 2;
    auto& fixed = f.runtime.agents[1];
    fixed = active;
    fixed.index = 1;
    fixed.state = {};
    fixed.state.position = Vec3{10, 3, 4} * scale;
    fixed.preferred = {};
    const auto original = fixed.state;
    f.runtime.reactiveCommands = std::array{active.preferred, axis * (.01F * scale)};
    std::array sources{AvoidanceMotionIntent{1, &f.controller, 1},
                       AvoidanceMotionIntent{2, nullptr, 1}};
    if (reversed)
        std::reverse(sources.begin(), sources.end());
    AvoidanceIntentSettings settings;
    settings.forecast(algorithm);
    if (budgetRefusal)
        settings.steps(1);
    MotionIntentAdmission admission;
    for (int call = 0; call < (budgetRefusal ? 2 : 1); ++call) {
        const auto result = admission.step(f.runtime, sources, settings);
        require(fixed.state.position == original.position && fixed.state.velocity == Vec3{}
                    && fixed.state.acceleration == Vec3{},
                "a null-controller intent must preserve exact stationary occupation");
        if (budgetRefusal)
            require(!result.applied() && f.runtime.commits == 0,
                    "refused or paced forecasts cannot publish moving stationary actors");
        else
            require(result.applied() && result.admission != AvoidanceAdmission::reactive
                        && result.status == AvoidanceIntentStatus::success,
                    "moving reactive stationary candidate requires a new certified forecast");
    }
}

void publicationGuard(bool drift) {
    Fixture f;
    f.runtime.agents[0].preferred = {};
    f.sources[0].controller = nullptr;
    f.runtime.reactiveCommands = std::array{drift ? Vec3{.01F, 0, 0} : Vec3{}, Vec3{}};
    static_cast<void>(f.runtime.prepareReactive());
    AvoidanceIntentResult result;
    const auto published =
        intent_admission_detail::publishReactive(f.runtime, f.sources, {}, result);
    require(published != drift && f.runtime.commits == (drift ? 0U : 1U),
            "shared publication boundary enforces stationary commands independently of recovery");
    require(f.runtime.agents[0].state.position == Vec3{}
                && f.runtime.agents[0].state.velocity == Vec3{}
                && f.runtime.agents[0].state.acceleration == Vec3{},
            "publication neither nudges nor accelerates stationary occupation");
}
} // namespace

void physicalStationaryIntentContracts() {
    for (const auto algorithm :
         {AvoidanceForecastAlgorithm::destination, AvoidanceForecastAlgorithm::stopping})
        for (const auto scale : {.1F, 1.F, 10.F})
            for (const Vec3 axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
                for (const bool reversed : {false, true})
                    for (const bool budgetRefusal : {false, true})
                        stationaryRecovery(scale, axis, algorithm, reversed, budgetRefusal);
    publicationGuard(false);
    publicationGuard(true);
}
