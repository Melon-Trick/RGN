#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <numeric>
#include <random>
#include <ratio>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "allocation_failure.h"
#include "beyond_the_stars/navigation/foundation/navigation_transform.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
using namespace beyond_the_stars;
namespace {
void require(bool ok, const char* why) {
    if (!ok)
        throw std::runtime_error(why);
}
void allocationFailures() {
    for (bool next : {false, true}) {
        std::size_t failures{};
        for (std::size_t ordinal = 0; ordinal < 2048; ++ordinal) {
            NavigationFormation job;
            require(job.add({1, {-2, 0, 0}, .1F, 1, 0}) && job.add({2, {2, 0, 0}, .1F, 1, 0}),
                    "allocation probe inputs");
            if (next)
                require(job.execute() && job.result()->status == PathStatus::success,
                        "allocation probe initial matching");
            bool completed{}, escaped{};
            allocation_failure::arm(ordinal);
            try {
                completed = next ? job.next() : job.execute();
            } catch (const std::bad_alloc&) {
                escaped = true;
            }
            const bool injected = allocation_failure::disarm();
            require(!escaped && completed && job.result(),
                    "formation allocation failure must complete with a result");
            if (!injected) {
                require(failures > 0 && job.result()->status == PathStatus::success,
                        "allocation sweep reached a successful matching");
                break;
            }
            ++failures;
            require(job.result()->status == PathStatus::budgetExceeded
                        && job.result()->assignments.empty() && !job.next(),
                    "allocation failure publishes no partial matching");
            require(ordinal + 1 < 2048, "allocation sweep must exhaust call sites");
        }
        std::cout << (next ? "next" : "execute") << ": " << failures
                  << " allocation refusals passed\n";
    }
}
void alternatives() {
    for (std::size_t n = 1; n <= 4; ++n) {
        const auto m = n + 1;
        std::vector<NavigationFormationAgent> agents;
        std::vector<NavigationFormationSlot> slots;
        std::vector<double> costs(n * m);
        agents.reserve(n);
        slots.reserve(m);
        for (std::size_t i = 0; i < n; ++i)
            agents.push_back({100 - i, {}, .1F, 1, m});
        for (std::size_t j = 0; j < m; ++j)
            slots.push_back({j + 1, {static_cast<float>(j * 2), 0, 0}, .2F});
        for (std::size_t k = 0; k < costs.size(); ++k)
            costs[k] =
                k % 7 == 3 ? std::numeric_limits<double>::infinity() : static_cast<double>(k % 3);
        std::vector<std::size_t> permutation(m);
        std::iota(permutation.begin(), permutation.end(), std::size_t{});
        std::set<std::vector<std::uint64_t>> expected;
        do {
            std::vector<std::uint64_t> ids;
            double cost{};
            for (std::size_t i = 0; i < n; ++i) {
                ids.push_back(slots[permutation[i]].id);
                cost += costs[i * m + permutation[i]];
            }
            if (std::isfinite(cost))
                expected.insert(std::move(ids));
        } while (std::next_permutation(permutation.begin(), permutation.end()));
        NavigationFormation job(NavigationFormationSettings{}
                                    .layout(NavigationFormationShape::custom)
                                    .assignments(512)
                                    .evaluations(10000000));
        for (const auto& agent : agents)
            require(job.add(agent), "ranked formation agent");
        require(job.slots(slots) && job.costs(costs) && !job.next() && job.execute(),
                "ranked assignment lifecycle");
        double previous = -1;
        std::set<std::vector<std::uint64_t>> observed;
        while (job.result()->status == PathStatus::success) {
            const auto& result = *job.result();
            require(result.totalCost >= previous, "matching costs must be nondecreasing");
            previous = result.totalCost;
            double oracle{};
            std::vector<std::uint64_t> ids;
            for (std::size_t i = 0; i < n; ++i) {
                const auto& assignment = result.assignments[i];
                require(assignment.agent == agents[i].id, "input order is retained");
                ids.push_back(assignment.slot);
                oracle += costs[i * m + assignment.slot - 1]
                          + (assignment.slot == agents[i].previousSlot ? 0 : .25);
            }
            require(oracle == result.totalCost && observed.insert(ids).second,
                    "ranked matching cost and uniqueness");
            require(job.next(), "next matching executed");
        }
        require(job.result()->status == PathStatus::noPath && observed == expected && !job.next(),
                "ranked matchings cover the exhaustive rectangular oracle");
    }
    NavigationFormation bounded(NavigationFormationSettings{}.assignments(1));
    require(bounded.add({1, {}, .1F, 1, 0}) && bounded.execute() && bounded.next()
                && bounded.result()->status == PathStatus::budgetExceeded,
            "rank cap is not a proof of exhaustion");
    NavigationFormation cancelled;
    require(cancelled.add({1, {}, .1F, 1, 0}) && cancelled.execute(), "cancelled ranking starts");
    cancelled.cancel();
    require(cancelled.next() && cancelled.result()->status == PathStatus::cancelled,
            "cancellation covers later partitions");
    NavigationFormation measured;
    require(measured.add({1, {}, .1F, 1, 0}) && measured.execute()
                && measured.result()->status == PathStatus::success,
            "measure generated matching work");
    NavigationFormation exact(
        NavigationFormationSettings{}.evaluations(measured.result()->evaluations));
    require(exact.add({1, {}, .1F, 1, 0}) && exact.execute()
                && exact.result()->status == PathStatus::success && exact.next()
                && exact.result()->status == PathStatus::budgetExceeded,
            "exactly exhausted generated matching budget is not invalid input");
}
NavigationFormationResult placeFormation(std::span<const NavigationFormationAgent> agents,
                                         const NavigationTransform& frame,
                                         const NavigationFormationSettings& settings,
                                         std::span<const NavigationFormationSlot> slots = {},
                                         std::span<const double> costs = {}) {
    NavigationFormation job(settings);
    require(job.frame(frame), "placement frame");
    for (const auto& agent : agents)
        require(job.add(agent), "placement agent");
    require(job.slots(slots) && job.costs(costs), "placement inputs");
    require(job.execute(), "placement execute");
    return *job.result();
}
void boundaries() {
    NavigationFormation job;
    const NavigationFormationAgent agent{1, {}, .2F, 1, 0};
    require(!job.result() && job.add(agent) && !job.add(agent), "admission/duplicate owner");
    require(!job.execute(-1), "invalid deadline leaves job open");
    require(job.execute() && job.result()->status == PathStatus::success, "single agent");
    const auto preserved = job.result()->assignments;
    require(!job.add({2, {}, .2F, 1, 0}) && !job.frame({}) && !job.slots({}) && !job.costs({})
                && !job.execute(),
            "one-shot lifetime");
    require(job.result()->assignments.front().position == preserved.front().position,
            "retained placement");
    NavigationFormation limited(NavigationFormationSettings{}.evaluations(1));
    require(limited.add(agent) && limited.execute(), "bounded job");
    require(limited.result()->status == PathStatus::budgetExceeded
                && limited.result()->assignments.empty(),
            "budget publishes no targets");
    NavigationFormation cancelled;
    require(cancelled.add(agent), "cancelled input");
    cancelled.cancel();
    require(cancelled.execute() && cancelled.result()->status == PathStatus::cancelled
                && cancelled.result()->assignments.empty(),
            "cancelled placement");
    NavigationFormation timed;
    require(timed.add(agent) && timed.execute(1.e-20)
                && timed.result()->status == PathStatus::timedOut,
            "deadline");
    const std::array<NavigationFormationAgent, 1> one{agent};
    const std::array<NavigationFormationSlot, 2> overlap{{{1, {}, .3F}, {2, {}, .3F}}};
    const auto config = NavigationFormationSettings{}.layout(NavigationFormationShape::custom);
    const auto invalid = placeFormation(one, {}, config, overlap);
    require(invalid.status == PathStatus::invalidRequest && invalid.assignments.empty(),
            "ambiguous slot capacities rejected");
    const auto narrow = placeFormation(one, {}, NavigationFormationSettings{}.passageWidth(.1F));
    require(narrow.status == PathStatus::noPath && narrow.assignments.empty(),
            "body cannot fit passage width");
    NavigationFormation invalidCost;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    require(!invalidCost.costs(std::span(&nan, 1)), "NaN cost rejected before execution");
}

void regroup(const char* output) {
    std::ofstream csv;
    if (output) {
        csv.open(output);
        require(bool(csv), "open native formation evidence");
        csv << std::setprecision(12)
            << "phase,shape,columns,narrowed,agent,slot,x,y,z,radius,cost,evaluations,milliseconds,"
               "passage_width\n";
    }
    std::vector<NavigationFormationAgent> agents;
    agents.reserve(9);
    for (std::size_t i = 0; i < 9; ++i)
        agents.push_back({i + 1, {float(i), 5, 0}, .3F, 2, 0});
    std::vector<NavigationFormationAssignment> original;
    for (int phase = 0; phase < 3; ++phase) {
        const float width = phase == 1 ? 1.1F : 0.F;
        const auto config = NavigationFormationSettings{}
                                .layout(NavigationFormationShape::wedge)
                                .passageWidth(width)
                                .reassignmentCost(1000);
        const auto start = std::chrono::steady_clock::now();
        const auto result = placeFormation(agents, {}, config);
        const auto milliseconds =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                .count();
        require(result.status == PathStatus::success, "regroup placement");
        require(result.narrowed == (phase == 1), "passage compression");
        if (phase == 0)
            original = result.assignments;
        for (std::size_t i = 0; i < agents.size(); ++i) {
            const auto& value = result.assignments[i];
            require(value.slot == original[i].slot, "stable ownership through compression");
            if (phase == 2)
                require(value.position == original[i].position, "restored formation targets");
            if (output)
                csv << phase << ',' << unsigned(result.shape) << ',' << result.columns << ','
                    << result.narrowed << ',' << value.agent << ',' << value.slot << ','
                    << value.position.x << ',' << value.position.y << ',' << value.position.z << ','
                    << agents[i].radius << ',' << value.cost << ',' << result.evaluations << ','
                    << milliseconds << ',' << width << '\n';
            // Supply a subsequent placement input, not a simulated trajectory.
            agents[i].position = value.position;
            agents[i].previousSlot = value.slot;
        }
    }
    if (output) {
        csv.close();
        require(bool(csv), "complete native formation evidence");
    }
}
} // namespace
int main(int argc, char** argv) {
    try {
        boundaries();
        allocationFailures();
        alternatives();
        regroup(argc > 1 ? argv[1] : nullptr);
        // Fixed external-oracle workload, deliberately reproducible rather than cryptographic.
        // NOLINTNEXTLINE(bugprone-random-generator-seed)
        std::mt19937 random(729);
        for (std::size_t trial = 0; trial < 210; ++trial) {
            const auto n = 1 + trial % 6, m = n + (trial % 2);
            std::vector<NavigationFormationAgent> agents;
            std::vector<NavigationFormationSlot> slots;
            std::vector<double> costs(n * m);
            agents.reserve(n);
            slots.reserve(m);
            for (std::size_t i = 0; i < n; ++i)
                agents.push_back({i + 1, {}, i % 2 ? .3F : .1F, 1, 1 + random() % m});
            for (std::size_t j = 0; j < m; ++j)
                slots.push_back({j + 1, {float(j * 2), 0, 0}, j % 2 ? .4F : .2F});
            for (double& cost : costs)
                cost = random() % 5 == 0 ? std::numeric_limits<double>::infinity()
                                         : double(random() % 31);
            NavigationFormationSettings config;
            config.shape = NavigationFormationShape::custom;
            config.switchPenalty = .25;
            auto result = placeFormation(agents, {}, config, slots, costs);
            std::vector<std::size_t> permutation(m);
            std::iota(permutation.begin(), permutation.end(), std::size_t{0});
            double expected = std::numeric_limits<double>::infinity();
            do {
                double cost{};
                for (std::size_t i = 0; i < n; ++i) {
                    const auto j = permutation[i];
                    if (agents[i].radius > slots[j].clearance) {
                        cost = std::numeric_limits<double>::infinity();
                        break;
                    }
                    cost += costs[i * m + j] + (agents[i].previousSlot != slots[j].id ? .25 : 0);
                }
                expected = std::min(expected, cost);
            } while (std::next_permutation(permutation.begin(), permutation.end()));
            if (std::isfinite(expected))
                require(result.status == PathStatus::success && result.totalCost == expected,
                        "Hungarian differs from exhaustive oracle");
            else
                require(result.status == PathStatus::noPath && result.assignments.empty(),
                        "infeasible matching");
        }
        std::size_t layouts{};
        for (auto mode : {NavigationFormationShape::line,
                          NavigationFormationShape::column,
                          NavigationFormationShape::grid,
                          NavigationFormationShape::wedge,
                          NavigationFormationShape::circle})
            for (std::size_t count = 1; count <= 17; ++count)
                for (float width : {0.F, 1.1F, 4.F}) {
                    std::vector<NavigationFormationAgent> agents;
                    agents.reserve(count);
                    for (std::size_t i = 0; i < count; ++i)
                        agents.push_back({i + 1, {float(i * 2), 0, 0}, i % 2 ? .4F : .2F, 2, 0});
                    const NavigationTransform frame{{5000, 6000, 7000}, {0, 0, 1}, {0, 1, 0}};
                    NavigationFormationSettings config;
                    config.shape = mode;
                    config.corridorWidth = width;
                    auto result = placeFormation(agents, frame, config);
                    require(result.status == PathStatus::success
                                && result.assignments.size() == count,
                            "generated layout");
                    for (std::size_t i = 0; i < count; ++i) {
                        if (width > 0)
                            require(
                                std::abs(
                                    frame.inverseTransformPoint(result.assignments[i].position).y)
                                        + agents[i].radius
                                    <= width / 2 + .001F,
                                "formation exceeds corridor width");
                        for (std::size_t j = i + 1; j < count; ++j)
                            require(distance(result.assignments[i].position,
                                             result.assignments[j].position)
                                        > agents[i].radius + agents[j].radius,
                                    "target body overlap");
                    }
                    ++layouts;
                }
        std::cout << "210 exhaustive assignments and " << layouts << " layouts passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
