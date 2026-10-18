#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/planning/coordination/navigation_arrival_layout.h>
#include <rgn/planning/coordination/navigation_rested_arrivals.h>
#include <rgn/planning/core/query_options.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>

namespace {
using namespace rgn;
using Status = NavigationRestedArrivalStatus;
using Participant = NavigationRestedArrivalParticipant;
constexpr NavigationArrivalSubset sentinel{{123, 456, 789}, .75F};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
bool same(NavigationArrivalSubset a, NavigationArrivalSubset b) {
    return a.position == b.position && a.tolerance == b.tolerance;
}
std::array<Participant, 3> cohort() {
    return {{{{1, 0, 0}, {}, {}, {{0, 0, 0}, 4}, .25F, true, true},
             {{0, 2, 0}, {}, {}, {{0, 0, 0}, 4}, .5F, true, true},
             {{4, 0, 0}, {}, {}, {{0, 0, 0}, 4}, .25F, false, false}}};
}
auto propose(std::span<const Participant> values,
             std::span<NavigationArrivalSubset> output,
             RetainedMemoryBudget& budget,
             const QueryControl& control = {}) {
    return proposeNavigationRestedArrivals(values, output, values.size(), budget, control);
}
void checkProposal(const Participant& value, NavigationArrivalSubset output) {
    if (!value.pending) {
        require(same(output, sentinel), "completed index remains untouched");
        return;
    }
    require(same(output, {value.position, value.executionTolerance}),
            "proposal preserves position and execution precision exactly");
    const double x = static_cast<double>(value.position.x)
                     - static_cast<double>(value.requestedRegion.position.x);
    const double y = static_cast<double>(value.position.y)
                     - static_cast<double>(value.requestedRegion.position.y);
    const double z = static_cast<double>(value.position.z)
                     - static_cast<double>(value.requestedRegion.position.z);
    require(std::sqrt(x * x + y * y + z * z) + static_cast<double>(output.tolerance)
                <= static_cast<double>(value.requestedRegion.tolerance),
            "independent oracle retains original closed region");
}
void transformedCohort(float scale, Vec3 shift, int axis, bool reverse) {
    auto values = cohort();
    const auto transform = [&](Vec3 v) {
        if (axis == 1)
            v = {v.z, v.x, v.y};
        if (axis == 2)
            v = {v.y, v.z, v.x};
        return v * scale + shift;
    };
    for (auto& value : values) {
        value.position = transform(value.position);
        value.requestedRegion.position = transform(value.requestedRegion.position);
        value.requestedRegion.tolerance *= scale;
        value.executionTolerance *= scale;
    }
    if (reverse)
        std::reverse(values.begin(), values.end());
    std::array<NavigationArrivalSubset, 3> output;
    output.fill(sentinel);
    RetainedMemoryBudget budget(65536);
    const auto result = propose(values, output, budget);
    require(result.status == Status::success && result.proposed == 2
                && result.peakBytes >= values.size() * sizeof(Participant) && budget.used() == 0,
            "complete admitted proposal releases scratch");
    for (std::size_t i = 0; i < values.size(); ++i)
        checkProposal(values[i], output[i]);
}
void transformContracts() {
    std::size_t variants{};
    for (const float scale : {.125F, 1.F, 16.F})
        for (const auto shift : {Vec3{}, Vec3{512, -256, 128}})
            for (int axis = 0; axis < 3; ++axis)
                for (bool reverse : {false, true}) {
                    transformedCohort(scale, shift, axis, reverse);
                    ++variants;
                }
    std::cout << "transform_variants=" << variants << '\n';
}
void cohortRefusals() {
    const auto run = [](auto mutate, Status expected) {
        auto values = cohort();
        mutate(values);
        std::array<NavigationArrivalSubset, 3> output;
        output.fill(sentinel);
        RetainedMemoryBudget budget(65536);
        const auto result = propose(values, output, budget);
        require(result.status == expected && result.proposed == 0 && budget.used() == 0,
                "explicit whole-cohort refusal");
        require(std::all_of(output.begin(), output.end(), [](auto v) { return same(v, sentinel); }),
                "refusal never partially writes output");
    };
    run([](auto& v) { v[1].allowRetarget = false; }, Status::denied);
    run([](auto& v) { v[1].velocity.x = std::numeric_limits<float>::denorm_min(); },
        Status::unavailable);
    run([](auto& v) { v[2].acceleration.z = .001F; }, Status::unavailable);
    run([](auto& v) { v[2].position.x = std::nextafter(4.F, 5.F); }, Status::unavailable);
    run([](auto& v) { v[0].position.x = std::nextafter(3.75F, 4.F); }, Status::unavailable);
    run([](auto& v) { v[1].executionTolerance = 5; }, Status::unavailable);
    run([](auto& v) { v[2].requestedRegion.tolerance = -1; }, Status::invalidInput);
    run(
        [](auto& v) {
            v[0].velocity.x = 1;
            v[2].executionTolerance = 0;
        },
        Status::invalidInput);
    run([](auto& v) { v[2].position.y = std::numeric_limits<float>::quiet_NaN(); },
        Status::invalidInput);
    run(
        [](auto& v) {
            for (auto& p : v)
                p.pending = false;
        },
        Status::notRequested);
}
struct ObservationPort {
    std::array<Participant, 3> values{cohort()};
    mutable std::size_t reads{};
    std::size_t writes{};
    bool invalidLast{};
    mutable bool prematureRead{};
    std::shared_ptr<std::atomic_bool> cancel;
    static std::optional<Participant> read(const void* data, std::size_t index) noexcept {
        const auto& port = *static_cast<const ObservationPort*>(data);
        port.prematureRead = port.prematureRead || port.writes != 0;
        ++port.reads;
        if (index == port.values.size() - 1) {
            if (port.cancel)
                port.cancel->store(true);
            if (port.invalidLast)
                return std::nullopt;
        }
        return port.values[index];
    }
    static void write(void* data, std::size_t, NavigationArrivalSubset) noexcept {
        ++static_cast<ObservationPort*>(data)->writes;
    }
};
void publicationBoundary() {
    for (int mode = 0; mode < 3; ++mode) {
        ObservationPort port;
        port.invalidLast = mode == 1;
        QueryControl control;
        if (mode == 2) {
            port.cancel = std::make_shared<std::atomic_bool>(false);
            control.cancellationFlag = port.cancel;
        }
        RetainedMemoryBudget budget(65536);
        const auto result =
            proposeNavigationRestedArrivals({&port, port.values.size(), &ObservationPort::read},
                                            {&port, port.values.size(), &ObservationPort::write},
                                            port.values.size(),
                                            budget,
                                            control);
        const std::array expected{Status::success, Status::invalidInput, Status::cancelled};
        require(result.status == expected[static_cast<std::size_t>(mode)]
                    && port.reads == port.values.size() && !port.prematureRead
                    && port.writes == (mode == 0 ? 2U : 0U) && budget.used() == 0,
                "capture exactly once; final cancellation/invalid read preserves all outputs");
    }
}
void admissionAndExecution() {
    const auto values = cohort();
    std::array<NavigationArrivalSubset, 3> output;
    output.fill(sentinel);
    RetainedMemoryBudget budget(65536), tiny(1);
    require(propose(values, output, tiny).status == Status::budgetExceeded && tiny.used() == 0,
            "explicit scratch cap refuses");
    auto occupied = budget.tryReserve(budget.maximum() - 1);
    require(occupied.has_value() && propose(values, output, budget).status == Status::budgetExceeded
                && budget.used() == budget.maximum() - 1,
            "preexisting owners cannot be evicted by scratch admission");
    occupied.reset();
    require(proposeNavigationRestedArrivals(std::span<const Participant>{values},
                                            std::span<NavigationArrivalSubset>{output},
                                            values.size() - 1,
                                            budget)
                    .status
                == Status::budgetExceeded,
            "explicit participant quota refuses without raising a default");
    QueryControl control;
    control.memoryBudget = std::make_shared<RetainedMemoryBudget>(1);
    require(propose(values, output, budget, control).status == Status::budgetExceeded
                && control.memoryBudget->used() == 0 && budget.used() == 0,
            "distinct shared ledger admits the same scratch");
    control.memoryBudget.reset();
    control.deadline = std::chrono::steady_clock::time_point::min();
    require(propose(values, output, budget, control).status == Status::timedOut,
            "deadline remains visible");
    control.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    require(propose(values, output, budget, control).status == Status::cancelled,
            "cancellation wins over expired deadline");
    require(std::all_of(output.begin(), output.end(), [](auto v) { return same(v, sentinel); }),
            "all admission/execution refusals preserve output");
    control = {};
    auto shared = std::make_shared<RetainedMemoryBudget>(65536);
    control.memoryBudget = shared;
    require(propose(values, output, *shared, control).status == Status::success
                && shared->used() == 0,
            "identical ledgers are charged once and released");
}
void boundaryAndInput() {
    auto values = cohort();
    values[0].position.x = 3.75F;
    std::array<NavigationArrivalSubset, 3> output;
    RetainedMemoryBudget budget(65536);
    require(propose(values, output, budget).status == Status::success,
            "exact closed subset boundary is admitted");
    require(
        proposeNavigationRestedArrivals({}, std::span<NavigationArrivalSubset>{output}, 3, budget)
                .status
            == Status::invalidInput,
        "missing cohort is invalid");
    require(
        proposeNavigationRestedArrivals(
            std::span<const Participant>{values}, std::span<NavigationArrivalSubset>{}, 3, budget)
                .status
            == Status::invalidInput,
        "missing output is invalid");
    require(proposeNavigationRestedArrivals(std::span<const Participant>{values},
                                            std::span<NavigationArrivalSubset>{output}.first(2),
                                            3,
                                            budget)
                    .status
                == Status::invalidInput,
            "output must address complete cohort indices");
}
} // namespace
int main() {
    try {
        transformContracts();
        cohortRefusals();
        publicationBoundary();
        admissionAndExecution();
        boundaryAndInput();
        std::cout << "rested arrival contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
