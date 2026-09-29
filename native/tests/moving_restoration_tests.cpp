#include <beyond_the_stars/motion/control/formation_motion_validation.h>
#include <beyond_the_stars/motion/control/moving_formation_failure.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/moving_progress_execution.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
using namespace beyond_the_stars;
using namespace beyond_the_stars::moving_formation_detail;
namespace {
void require(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}
class Room final : public TrajectoryConstraint {
public:
    bool narrow{};
    std::uint64_t revision = 1;
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, revision, 0};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && (!narrow || std::abs(p.y) < .6F);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        return contains(a) && contains(b);
    }
};
struct Fixture {
    NavigationMovingFormationSettings settings;
    QueryControl control;
    std::shared_ptr<Room> terrain = std::make_shared<Room>();
    std::array<NavigationMovingFormationAgent, 2> agents;
    Fixture() {
        settings.behavior(NavigationMovingFormationMode::adaptive)
            .retiming(12, .65F)
            .checks(1000000);
        settings.formation.layout(NavigationFormationShape::line).separation(2);
        settings.schedule.step(1.F / 60.F).steps(20000);
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(8 * 1024 * 1024);
        for (std::size_t i = 0; i < agents.size(); ++i) {
            auto& agent = agents[i];
            agent.id = i + 1;
            agent.terrain = terrain;
            agent.reservationRadius = .2F;
            agent.profile.domains = {navigation_domains::volume};
            agent.profile.radius = .2F;
            agent.profile.maximumSpeed = 1.5F;
            agent.observed.position = {-2.F * static_cast<float>(i), 0, 0};
        }
    }
    Work work() {
        Work value{
            settings,
            control,
            agents,
            NavigationMovingFormationResult{control.memoryBudget.get()},
            SharedBudgetVector<TrajectoryConstraintStamp>{
                SharedBudgetAllocator<TrajectoryConstraintStamp>{control.memoryBudget.get()}}};
        value.result.status = PathStatus::success;
        value.result.failure = NavigationMovingFormationFailure::none;
        for (const auto& agent : agents) {
            value.stamps.push_back(agent.terrain->stamp());
            auto points = value.storage<NavigationTimedPoint>();
            points.push_back({agent.observed.position, 0});
            value.result.tracks.push_back(
                {agent.id, agent.reservationRadius, std::move(points), agent.terrain->stamp(), {}});
        }
        value.result.frames.push_back({{}, 6, 1, NavigationFormationShape::column, 1, true, 0});
        return value;
    }
};
void retainedArrival(const Work& work) {
    require(work.result.tracks.size() == 2 && work.result.legs == 0,
            "refused restoration retains prior program");
    for (std::size_t i = 0; i < 2; ++i)
        require(work.result.tracks[i].points.size() == 1
                    && work.result.tracks[i].points.front().position
                           == work.agents[i].observed.position,
                "rollback retains exact points and clock");
    require(work.result.frames.back().columns == 1 && work.result.frames.back().narrowed
                && work.result.frames.back().seconds == 0,
            "rollback retains final layout diagnostics");
}
void successAndOrdinaryRefusal() {
    Fixture fixture;
    {
        auto work = fixture.work();
        restoreTerminal(work, {});
        require(work.result.restoration.attempted
                    && work.result.restoration.status == PathStatus::success
                    && work.result.restoration.failure == NavigationMovingFormationFailure::none,
                "successful restoration diagnostic");
        require(work.result.legs == 1 && !work.result.frames.back().narrowed,
                "physical terminal assembly replaces contracted layout");
        const auto goal = generateFormationLayout(2, .2F, {}, fixture.settings.formation);
        for (std::size_t i = 0; i < 2; ++i) {
            require(work.result.tracks[i].points.back().position == goal.slots[i].position,
                    "restoration retains stable requested slot");
            MovementState state;
            state.position = fixture.agents[i].observed.position;
            for (std::size_t k = 1; k < work.result.tracks[i].points.size(); ++k) {
                auto next = physicalStep(fixture.agents[i].profile,
                                         state,
                                         work.result.tracks[i].points[k].position,
                                         fixture.settings.schedule.timeStep);
                require(next.has_value(), "terminal assembly all physical samples");
                state = *next;
            }
            require(state.velocity == Vec3{} && state.acceleration == Vec3{},
                    "terminal hold begins only after exact physical rest");
        }
    }
    require(fixture.control.memoryBudget->used() == 0, "terminal result releases owned storage");
    fixture.terrain->narrow = true;
    auto work = fixture.work();
    restoreTerminal(work, {});
    retainedArrival(work);
    require(work.result.status == PathStatus::success
                && work.result.failure == NavigationMovingFormationFailure::none
                && work.result.restoration.attempted
                && work.result.restoration.status == PathStatus::noPath
                && work.result.restoration.failure == NavigationMovingFormationFailure::terrain,
            "ordinary refusal retains success with separate explicit reason");
    require(work.result.checks > 0, "refused restoration work remains charged");
}
void dynamicRollback() {
    Fixture fixture;
    fixture.settings.maximumRetimingPasses = 1;
    for (auto& agent : fixture.agents)
        agent.profile.maximumAcceleration = agent.profile.maximumDeceleration = .1F;
    auto work = fixture.work();
    restoreTerminal(work, {});
    retainedArrival(work);
    require(work.result.status == PathStatus::success
                && work.result.restoration.status == PathStatus::noPath
                && work.result.restoration.failure == NavigationMovingFormationFailure::dynamics
                && work.result.steps > 0,
            "failed physical trial rolls back samples but retains consumed steps and reason");
}
void globalRefusal(int mode) {
    Fixture fixture;
    auto work = fixture.work();
    std::optional<RetainedMemoryBudget::Reservation> occupied;
    if (mode == 0)
        fixture.settings.maximumChecks = 1;
    if (mode == 1)
        fixture.control.cancellationFlag = std::make_shared<const std::atomic_bool>(true);
    if (mode == 2)
        fixture.terrain->revision = 2;
    if (mode == 3)
        occupied = fixture.control.memoryBudget->tryReserve(fixture.control.memoryBudget->maximum()
                                                            - fixture.control.memoryBudget->used());
    PathStatus status = PathStatus::success;
    NavigationMovingFormationFailure failure = NavigationMovingFormationFailure::none;
    try {
        restoreTerminal(work, {});
    } catch (...) {
        failure = work.result.failure;
        classifyCurrentFailure(status, failure);
    }
    const auto expected = mode == 1   ? PathStatus::cancelled
                          : mode == 2 ? PathStatus::staleVolume
                                      : PathStatus::budgetExceeded;
    require(status == expected && work.result.restoration.status == expected,
            "quota cancellation and stale support refuse the complete program");
    retainedArrival(work);
}
} // namespace
int main() {
    try {
        successAndOrdinaryRefusal();
        dynamicRollback();
        for (int mode = 0; mode < 4; ++mode)
            globalRefusal(mode);
        std::cout << "Restoration physical success, ordinary rollback, quotas, cancellation and "
                     "stale support PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
