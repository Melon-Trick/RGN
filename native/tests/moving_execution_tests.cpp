#include <beyond_the_stars/framework/memory/retained_memory_budget.h>
#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_failure.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::moving_formation_detail;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Support final : public TrajectoryConstraint {
public:
    mutable std::size_t queries{};
    std::uint64_t revision{};
    bool allowed{true};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, revision};
    }
    bool contains(Vec3 point) const override {
        return allowed && point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float) const override {
        ++queries;
        return contains(from) && contains(to);
    }
};
struct Fixture {
    NavigationMovingFormationSettings settings;
    QueryControl control;
    std::shared_ptr<Support> support{std::make_shared<Support>()};
    std::vector<NavigationMovingFormationAgent> agents;
    std::vector<NavigationTimedPoint> forecast;
    explicit Fixture(std::size_t count) : agents(count) {
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
        settings.schedule.timeStep = .1F;
        for (std::size_t i = 0; i < count; ++i) {
            agents[i].id = i + 1;
            agents[i].terrain = support;
            agents[i].reservationRadius = .2F;
        }
        for (int point = 0; point <= 64; ++point)
            forecast.push_back({{static_cast<float>(point), 0, 0}, double(point) * .1});
    }
    static Vec3 position(std::size_t member) {
        return {2 * static_cast<float>(member), 0, 0};
    }
    Work work() const {
        Work result{settings,
                    control,
                    agents,
                    NavigationMovingFormationResult{control.memoryBudget.get()},
                    {}};
        result.stamps = result.storage<TrajectoryConstraintStamp>(agents.size());
        for (std::size_t i = 0; i < agents.size(); ++i) {
            result.stamps[i] = support->stamp();
            auto points = result.storage<NavigationTimedPoint>();
            points.push_back({position(i), 0});
            result.result.tracks.push_back(
                {agents[i].id, .2F, std::move(points), support->stamp(), {}});
        }
        return result;
    }
};
void retryBudget(std::size_t count) {
    Fixture fixture(count);
    fixture.settings.maximumChecks = 128;
    auto work = fixture.work();
    const bool accepted = work.append(fixture.forecast, 64, [&](std::size_t member, float phase) {
        auto point = Fixture::position(member);
        if (phase == 1 && member + 1 == count)
            point.x += 10;
        return std::optional{point};
    });
    require(!accepted && fixture.support->queries == 0,
            "late dynamic refusal does not spend terrain budget on an unusable timing");
    for (const auto& track : work.result.tracks)
        require(track.points.size() == 1, "dynamic refusal rolls back every provisional member");
    fixture.settings.maximumChecks = 1000000;
    require(work.append(
                fixture.forecast,
                64,
                [](std::size_t member, float) { return std::optional{Fixture::position(member)}; }),
            "same transaction accepts a valid retry");
    require(fixture.support->queries == 64 * count, "every accepted terrain chord is certified");
    for (const auto& track : work.result.tracks)
        require(track.points.size() == 65, "accepted retry contains exactly one full forecast");
}
template <class Operation>
void refuses(Operation&& operation, PathStatus expected) {
    try {
        operation();
    } catch (const query_detail::QueryFailure& failure) {
        require(failure.status == expected, "expected typed refusal");
        return;
    }
    throw std::runtime_error("unsafe execution accepted");
}
void certification() {
    Fixture fixture(12);
    const auto stationary = [](std::size_t member, float) {
        return std::optional{Fixture::position(member)};
    };
    auto work = fixture.work();
    fixture.support->allowed = false;
    refuses([&] { (void)work.append(fixture.forecast, 64, stationary); }, PathStatus::noPath);
    fixture.support->allowed = true;
    auto stale = fixture.work();
    ++fixture.support->revision;
    refuses([&] { (void)stale.append(fixture.forecast, 64, stationary); }, PathStatus::staleVolume);
    auto collision = fixture.work();
    collision.result.tracks[1].points[0].position = {};
    refuses(
        [&] {
            (void)collision.append(fixture.forecast, 64, [](std::size_t member, float) {
                return std::optional{Fixture::position(member == 1 ? 0 : member)};
            });
        },
        PathStatus::noPath);
    auto moving = fixture.work();
    require(!moving.append(fixture.forecast,
                           64,
                           [](std::size_t member, float phase) {
                               return std::optional{Fixture::position(member)
                                                    + Vec3{phase * .25F, 0, 0}};
                           }),
            "nonzero terminal velocity cannot be published");
    fixture.control.cancellationFlag = std::make_shared<std::atomic<bool>>(true);
    auto cancelled = fixture.work();
    refuses([&] { (void)cancelled.append(fixture.forecast, 64, stationary); },
            PathStatus::cancelled);
}
} // namespace
int main() {
    try {
        for (std::size_t count : {2U, 12U, 28U})
            retryBudget(count);
        certification();
        return 0;
    } catch (const query_detail::QueryFailure& error) {
        std::cerr << "unexpected query refusal: " << static_cast<int>(error.status) << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
