#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_arrival_placement.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
std::array<NavigationArrivalLayoutParticipant, 4> participants(float scale = 1, Vec3 shift = {}) {
    std::array<NavigationArrivalLayoutParticipant, 4> values;
    const std::array starts{Vec3{-8, -3, 0}, Vec3{-7, 1, 0}, Vec3{-9, 4, 0}, Vec3{-6, -1, 0}};
    for (std::size_t i = 0; i < values.size(); ++i)
        values[i] = {starts[i] * scale + shift,
                     Vec3{6, 0, 0} * scale + shift,
                     {},
                     .3F * scale,
                     {0, 0, 1},
                     4 * scale,
                     .25F * scale};
    return values;
}
double squared(Vec3 a, Vec3 b) {
    const double x = static_cast<double>(a.x) - static_cast<double>(b.x);
    const double y = static_cast<double>(a.y) - static_cast<double>(b.y);
    const double z = static_cast<double>(a.z) - static_cast<double>(b.z);
    return x * x + y * y + z * z;
}
auto prepare(std::span<const NavigationArrivalLayoutParticipant> input,
             std::span<NavigationArrivalSubset> output,
             RetainedMemoryBudget& budget,
             const QueryControl& control = {},
             NavigationArrivalPlacementAlgorithm algorithm =
                 NavigationArrivalPlacementAlgorithm::minimumCostPerimeter) {
    return prepareNavigationArrivalPlacement(algorithm, input, output, 1, 4, .05F, budget, control);
}
void assignmentOracle() {
    for (const auto scale : {.5F, 1.F, 4.F})
        for (const auto shift : {Vec3{}, Vec3{48, -24, 16}}) {
            auto values = participants(scale, shift);
            std::array<NavigationArrivalSubset, 4> outputs{};
            RetainedMemoryBudget budget(65536);
            const auto result = prepare(values, outputs, budget);
            require(result.status == PathStatus::success && result.peakBytes > 0
                        && budget.used() == 0,
                    "complete preparation releases admitted scratch");
            double actual{};
            for (std::size_t i = 0; i < values.size(); ++i) {
                actual += squared(values[i].start, outputs[i].position);
                require(std::sqrt(squared(outputs[i].position, values[i].goal))
                                + static_cast<double>(outputs[i].tolerance)
                            <= static_cast<double>(values[i].arrivalTolerance),
                        "original requested region is preserved");
                for (std::size_t j = 0; j < i; ++j)
                    require(std::sqrt(squared(outputs[i].position, outputs[j].position)) + 1.e-5
                                >= static_cast<double>(values[i].radius)
                                       + static_cast<double>(values[j].radius)
                                       + static_cast<double>(outputs[i].tolerance)
                                       + static_cast<double>(outputs[j].tolerance),
                            "all terminal subsets retain body and tracking clearance");
            }
            std::array<std::size_t, 4> order{0, 1, 2, 3};
            double best = std::numeric_limits<double>::infinity();
            do {
                double cost{};
                for (std::size_t i = 0; i < values.size(); ++i)
                    cost += squared(values[i].start, outputs[order[i]].position);
                best = std::min(best, cost);
            } while (std::next_permutation(order.begin(), order.end()));
            require(std::abs(actual - best) <= 1.e-10 * std::max(1., best),
                    "independent exhaustive assignment oracle");
            std::reverse(values.begin(), values.end());
            std::array<NavigationArrivalSubset, 4> reversed{};
            require(prepare(values, reversed, budget).status == PathStatus::success,
                    "reversed cohort prepares");
            for (std::size_t i = 0; i < values.size(); ++i)
                require(reversed[i].position == outputs[values.size() - 1 - i].position,
                        "host input order does not change the assignment");
        }
}
void groupAxes() {
    for (int axis = 0; axis < 3; ++axis) {
        auto first = participants();
        auto second = participants();
        std::vector<NavigationArrivalLayoutParticipant> values;
        const auto rotate = [&](Vec3 value) {
            if (axis == 1)
                return Vec3{value.z, value.x, value.y};
            if (axis == 2)
                return Vec3{value.y, value.z, value.x};
            return value;
        };
        for (auto& value : first) {
            value.start = rotate(value.start);
            value.goal = rotate(value.goal);
            value.up = rotate(value.up);
            values.push_back(value);
        }
        for (auto& value : second) {
            value.start = rotate(value.start * -1);
            value.goal = rotate(value.goal * -1);
            value.up = rotate(value.up);
            values.push_back(value);
        }
        std::vector<NavigationArrivalSubset> output(values.size());
        RetainedMemoryBudget budget(65536);
        require(prepare(values, output, budget).status == PathStatus::success,
                "independent common-goal groups on three axes");
        for (std::size_t i = 0; i < values.size(); ++i) {
            require(std::abs(dot(output[i].position - values[i].goal, values[i].up)) < 1.e-5F,
                    "perimeter stays in the participant tangent plane");
            require(std::sqrt(squared(output[i].position, values[i].goal))
                            + static_cast<double>(output[i].tolerance)
                        <= static_cast<double>(values[i].arrivalTolerance),
                    "assignment cannot cross distinct requested regions");
        }
    }
}
void refusals() {
    const auto values = participants();
    const NavigationArrivalSubset sentinel{{123, 456, 789}, .75F};
    std::array<NavigationArrivalSubset, 4> output;
    output.fill(sentinel);
    RetainedMemoryBudget small(1), budget(65536);
    require(prepare(values, output, small).status == PathStatus::budgetExceeded
                && small.used() == 0,
            "admission refusal releases scratch");
    QueryControl control;
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    control.cancellationFlag = cancellation;
    require(prepare(values, output, budget, control).status == PathStatus::cancelled,
            "cancellation is explicit");
    control.cancellationFlag.reset();
    control.deadline = std::chrono::steady_clock::time_point::min();
    require(prepare(values, output, budget, control).status == PathStatus::timedOut,
            "expired deadline is explicit");
    control = {};
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    require(prepare(values, output, budget, control).status == PathStatus::budgetExceeded
                && budget.used() == 0 && control.memoryBudget->used() == 0,
            "shared admission composes and rolls back");
    auto narrow = values;
    for (auto& value : narrow)
        value.arrivalTolerance = .25F;
    require(prepare(narrow, output, budget).status == PathStatus::noPath,
            "finite perimeter refuses a narrow region");
    for (const auto& value : output)
        require(value.position == sentinel.position && value.tolerance == sentinel.tolerance,
                "every refused preparation preserves all caller outputs");
    require(prepare(values, output, budget).status == PathStatus::success,
            "retry after refusals is independent");
}
void admissionBoundaries() {
    const auto values = participants();
    std::array<NavigationArrivalSubset, 4> output{};
    RetainedMemoryBudget ample(65536);
    const auto peak = prepare(values, output, ample).peakBytes;
    require(peak > 1, "boundary reference allocates scratch");
    for (const auto limit : {peak / 2, peak - 1, peak}) {
        RetainedMemoryBudget budget(limit);
        const auto result = prepare(values, output, budget);
        require(result.status == (limit == peak ? PathStatus::success : PathStatus::budgetExceeded)
                    && budget.used() == 0,
                "exact admission boundary and release after partial allocation");
    }
    QueryControl execution;
    auto flag = std::make_shared<std::atomic_bool>(false);
    execution.cancellationFlag = flag;
    struct Capture {
        std::span<const NavigationArrivalLayoutParticipant> values;
        std::atomic_bool& cancellation;
    } capture{values, *flag};
    const NavigationArrivalParticipants reader(
        &capture,
        values.size(),
        [](const void* data,
           std::size_t index) noexcept -> std::optional<NavigationArrivalLayoutParticipant> {
            const auto& source = *static_cast<const Capture*>(data);
            if (index + 1 == source.values.size())
                source.cancellation.store(true, std::memory_order_relaxed);
            return source.values[index];
        });
    const NavigationArrivalSubset sentinel{{123, 456, 789}, .75F};
    output.fill(sentinel);
    const auto result =
        prepareNavigationArrivalPlacement(NavigationArrivalPlacementAlgorithm::minimumCostPerimeter,
                                          reader,
                                          std::span<NavigationArrivalSubset>{output},
                                          1,
                                          4,
                                          .05F,
                                          ample,
                                          execution);
    require(result.status == PathStatus::cancelled && ample.used() == 0,
            "interruption after capture releases admitted scratch");
    for (const auto& value : output)
        require(value.position == sentinel.position && value.tolerance == sentinel.tolerance,
                "mid-call cancellation preserves every output");
}
void legacyGrid() {
    const auto values = participants();
    std::array<NavigationArrivalSubset, 4> output{};
    RetainedMemoryBudget budget(65536);
    require(
        prepare(values, output, budget, {}, NavigationArrivalPlacementAlgorithm::tangentGrid).status
            == PathStatus::success,
        "grid cohort adapter");
    for (std::size_t i = 0; i < values.size(); ++i) {
        const auto old = proposeNavigationArrivalRegion(
            NavigationArrivalLayoutAlgorithm::tangentGrid,
            std::span<const NavigationArrivalLayoutParticipant>{values},
            i,
            1,
            4,
            .05F);
        require(old.subset && old.subset->position == output[i].position
                    && old.subset->tolerance == output[i].tolerance,
                "grid proposals remain exactly unchanged");
    }
}
void transport() {
    const auto values = participants();
    struct Extended {
        RgnArrivalLayoutParticipant value;
        std::uint64_t canary;
    };
    std::array<Extended, 4> input;
    for (std::size_t i = 0; i < values.size(); ++i) {
        const auto& v = values[i];
        auto& c = input[i];
        c.value = RGN_ARRIVAL_LAYOUT_PARTICIPANT_INIT;
        c.value.struct_size = sizeof(Extended);
        c.canary = 123456;
        c.value.start = {v.start.x, v.start.y, v.start.z};
        c.value.goal = {v.goal.x, v.goal.y, v.goal.z};
        c.value.up = {v.up.x, v.up.y, v.up.z};
        c.value.radius = v.radius;
        c.value.arrival_tolerance = v.arrivalTolerance;
        c.value.waypoint_tolerance = v.waypointTolerance;
    }
    std::array<RgnArrivalLayoutResult, 4> output;
    for (auto& value : output)
        value = RGN_ARRIVAL_LAYOUT_RESULT_INIT;
    RgnArrivalPlacementInfo info = RGN_ARRIVAL_PLACEMENT_INFO_INIT;
    RgnNativeApi api = RGN_NATIVE_API_INIT;
    require(rgn_native_get_api(RGN_NATIVE_ABI_VERSION_MAJOR, &api) == RGN_NAVIGATION_SUCCESS
                && api.arrival_placement_prepare,
            "negotiated placement dispatch");
    require(api.arrival_placement_prepare(&input[0].value,
                                          4,
                                          sizeof(Extended),
                                          RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER,
                                          1,
                                          4,
                                          .05F,
                                          65536,
                                          nullptr,
                                          output.data(),
                                          4,
                                          &info)
                    == RGN_NAVIGATION_SUCCESS
                && info.status == RGN_PATH_SUCCESS,
            "C strided placement succeeds");
    std::array<NavigationArrivalSubset, 4> expected{};
    RetainedMemoryBudget budget(65536);
    require(prepare(values, expected, budget).status == PathStatus::success, "C++ comparison");
    for (std::size_t i = 0; i < values.size(); ++i)
        require(input[i].canary == 123456 && output[i].has_subset
                    && expected[i].position
                           == Vec3{output[i].position.x, output[i].position.y, output[i].position.z}
                    && expected[i].tolerance == output[i].tolerance,
                "C/C++ exact placement parity and immutable extended records");
    require(api.arrival_placement_prepare(&input[0].value,
                                          4,
                                          sizeof(Extended),
                                          RGN_ARRIVAL_PLACEMENT_MINIMUM_COST_PERIMETER,
                                          1,
                                          4,
                                          .05F,
                                          65536,
                                          nullptr,
                                          output.data(),
                                          3,
                                          &info)
                == RGN_NAVIGATION_INVALID_ARGUMENT,
            "short output is a transport refusal");
}
} // namespace
int main() {
    try {
        assignmentOracle();
        groupAxes();
        refusals();
        admissionBoundaries();
        legacyGrid();
        transport();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "arrival placement: assignment oracle, geometry, order, admission/execution, C "
                 "ABI passed\n";
}
