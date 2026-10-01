#include <beyond_the_stars/motion/control/moving_formation_work.h>
#include <beyond_the_stars/planning/core/query_failure.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <exception>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>

#include "beyond_the_stars/framework/memory/retained_memory_budget.h"
#include "beyond_the_stars/motion/control/formation_separation_workspace.h"
#include "beyond_the_stars/motion/control/navigation_moving_formation.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/planning/core/query_options.h"
#include "swept_sphere_contract.h"

using namespace beyond_the_stars;
using namespace beyond_the_stars::moving_formation_detail;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Fixture {
    NavigationMovingFormationSettings settings;
    QueryControl control;
    std::vector<NavigationMovingFormationAgent> agents;
    std::vector<Vec3> from, to;
    explicit Fixture(std::size_t count) : agents(count), from(count), to(count) {
        control.memoryBudget = std::make_shared<RetainedMemoryBudget>(65536);
        for (std::size_t i = 0; i < count; ++i) {
            agents[i].id = i + 1;
            agents[i].reservationRadius = .2F;
            from[i] = {2 * static_cast<float>(i), 0, 0};
            to[i] = from[i] + Vec3{.75F, 0, 0};
        }
    }
    Work work() const {
        return {settings,
                control,
                agents,
                NavigationMovingFormationResult{control.memoryBudget.get()},
                {}};
    }
    PathStatus certify(Work& work) const {
        try {
            work.certifySeparation(from, to);
            return PathStatus::success;
        } catch (const query_detail::QueryFailure& error) {
            return error.status;
        }
    }
    bool oracle() const {
        for (std::size_t a = 0; a < agents.size(); ++a)
            for (std::size_t b = a + 1; b < agents.size(); ++b) {
                const std::array before{from[a] + agents[a].reservationOffset,
                                        from[b] + agents[b].reservationOffset};
                const std::array after{to[a] + agents[a].reservationOffset,
                                       to[b] + agents[b].reservationOffset};
                if (!motion_test::separatedSweeps(before,
                                                  after,
                                                  double(agents[a].reservationRadius)
                                                      + double(agents[b].reservationRadius)))
                    return false;
            }
        return true;
    }
};
void adversarial() {
    Fixture fixture(32);
    auto work = fixture.work();
    require(fixture.certify(work) == PathStatus::success, "separated sweeps");
    fixture.from[0] = {-2, 0, 0};
    fixture.from[1] = {2, 0, 0};
    fixture.to[0] = {2, 0, 0};
    fixture.to[1] = {-2, 0, 0};
    require(!fixture.oracle() && fixture.certify(work) == PathStatus::noPath,
            "interior crossing refused despite clear endpoints");
    fixture.from[0] = fixture.to[0] = {0, 0, 0};
    fixture.agents[0].reservationRadius = fixture.agents[1].reservationRadius = .25F;
    fixture.from[1] = fixture.to[1] = {.5F, 0, 0};
    require(fixture.certify(work) == PathStatus::noPath, "tangent spheres remain candidates");
    fixture.from[1] = fixture.to[1] = {2, 0, 0};
    fixture.agents[1].reservationOffset = {-2, 0, 0};
    require(!fixture.oracle() && fixture.certify(work) == PathStatus::noPath,
            "reservation offsets included in bounds");
}
void randomized() {
    // NOLINTNEXTLINE(bugprone-random-generator-seed): reproducible geometry oracle.
    std::mt19937 random(20261001);
    std::uniform_real_distribution<float> position(-10, 10), movement(-4, 4), radius(.05F, .5F);
    std::size_t verified{}, accepted{}, refused{};
    for (auto count : {2U, 8U, 9U, 16U, 32U, 64U, 128U})
        for (float scale : {.01F, 1.F, 1000.F}) {
            Fixture fixture(count);
            auto work = fixture.work();
            auto scratch = work.storage<FormationSweepBounds>();
            for (int sample = 0; sample < 30; ++sample) {
                work.result.checks = 0;
                for (std::size_t i = 0; i < count; ++i) {
                    fixture.from[i] =
                        Vec3{position(random), position(random), position(random)} * scale;
                    fixture.to[i] =
                        fixture.from[i]
                        + Vec3{movement(random), movement(random), movement(random)} * scale;
                    fixture.agents[i].reservationRadius = radius(random) * scale;
                    fixture.agents[i].reservationOffset = {0, 0, movement(random) * scale};
                }
                const auto status = fixture.certify(work);
                require(status == PathStatus::success || status == PathStatus::noPath,
                        "random scene has a physical verdict");
                const bool safe = status == PathStatus::success;
                require(safe == fixture.oracle(), "independent double all-pairs oracle");
                std::vector<Vec3> offsets;
                for (auto& agent : fixture.agents) {
                    offsets.push_back(agent.reservationOffset);
                    agent.reservationOffset = {};
                }
                require(!separationConflict(work, {fixture.from, fixture.to, offsets}, scratch)
                            == safe,
                        "local-frame offsets use the same independent oracle");
                ++verified;
                safe ? ++accepted : ++refused;
            }
        }
    require(accepted && refused, "both outcomes exercised");
    std::cout << "oracle cases=" << verified << " accepted=" << accepted << " refused=" << refused
              << '\n';
}
void bounded() {
    Fixture fixture(128);
    fixture.settings.checks(4096);
    {
        auto work = fixture.work();
        require(fixture.certify(work) == PathStatus::success,
                "128 separated sweeps fit below the 8128-pair exhaustive cost");
        const auto firstChecks = work.result.checks;
        const auto bytes = fixture.control.memoryBudget->used();
        require(bytes > 0 && bytes <= 128 * sizeof(FormationSweepBounds), "scratch charged");
        work.result.checks = 0;
        fixture.settings.checks(511);
        require(fixture.certify(work) == PathStatus::success
                    && fixture.control.memoryBudget->used() == bytes,
                "coherent sweeps fit the smaller repeat budget without reallocating");
        std::cout << "scale checks=" << firstChecks << " scratch_bytes=" << bytes << '\n';
    }
    require(fixture.control.memoryBudget->used() == 0, "scratch released");
    fixture.settings.checks(3);
    auto work = fixture.work();
    require(fixture.certify(work) == PathStatus::budgetExceeded && work.result.checks == 3,
            "bounds construction and sorting honor quota");
    fixture.settings.checks(129);
    work.result.checks = 0;
    require(fixture.certify(work) == PathStatus::budgetExceeded && work.result.checks == 129,
            "sorting remains interruptible");
    fixture.settings.checks(130);
    work.result.checks = 0;
    for (std::size_t member = 0; member < fixture.agents.size(); ++member)
        fixture.from[member] = fixture.to[member] = {-2 * static_cast<float>(member), 0, 0};
    require(fixture.certify(work) == PathStatus::budgetExceeded && work.separationBounds.empty(),
            "interrupted reorder discards its possibly partial permutation");
    fixture.settings.checks(100000);
    work.result.checks = 0;
    require(fixture.certify(work) == PathStatus::success && fixture.oracle(),
            "reused workspace recovers after interrupted reorder");
    fixture.control.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(fixture.certify(work) == PathStatus::cancelled, "cancellation honored");
    Fixture constrained(32);
    constrained.control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    bool refused = false;
    try {
        auto constrainedWork = constrained.work();
        (void)constrained.certify(constrainedWork);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        refused = true;
    }
    require(refused && constrained.control.memoryBudget->used() == 0,
            "memory refusal leaves no uncharged workspace");
}
} // namespace
int main() {
    try {
        adversarial();
        randomized();
        bounded();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
