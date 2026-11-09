// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering_guard.h>
#include "support/tracking_resource.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {
using namespace rgn;
using rgn_tests::TrackingResource;
constexpr SteeringGuardLimits limits{2, 16, 8, 65536};
constexpr SteeringCondition supported{SteeringSupportCondition::present, {}};
constexpr SteeringCondition airborne{SteeringSupportCondition::absent, {}};
constexpr SteeringCondition slow{SteeringSupportCondition::any, .5};
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class T>
concept TemporaryView = requires(T&& value) { std::move(value).view(); };
static_assert(!TemporaryView<SteeringGuards>);
SteeringGuardBuild
example(WorkBudget& work, std::pmr::memory_resource& memory, SteeringGuardLimits cap = limits) {
    return SteeringGuardBuilder(cap, work, memory)
        .all()
        .test(supported)
        .negate()
        .test(slow)
        .end()
        .end()
        .test(airborne)
        .build();
}
MovementState state(bool ground, double speed) {
    return {{},
            {speed, 0, 0},
            ground ? std::optional<MovementSupport>{MovementSupport{1}} : std::nullopt,
            0};
}
void logic() {
    TrackingResource memory;
    WorkBudget work{10000};
    auto result = example(work, memory);
    require(result.status == SteeringStatus::ready && result.guards.has_value(),
            "construct forest");
    const auto& guards = *result.guards;
    const auto nodes = guards.view().nodes;
    require(nodes.size() == 5 && guards.conditions() == 2, "compact two-root syntax");
    constexpr std::array<std::size_t, 5> parents{0, 0, 0, 2, 4}, ends{4, 2, 4, 4, 5};
    for (std::size_t i = 0; i < nodes.size(); ++i)
        require(nodes[i].parent == parents[i] && nodes[i].end == ends[i], "canonical preorder");
    for (const auto ground : {false, true})
        for (const auto speed : {0., .5, 1.}) {
            auto selected = selectSteeringBranch(
                guards.view(), guards.conditions(), 2, state(ground, speed), work);
            const auto expected = !ground ? 1U : speed > .5 ? 0U : 2U;
            require(selected.status == SteeringStatus::ready && selected.branch == expected,
                    "truth table and explicit fallback");
        }
    auto either =
        SteeringGuardBuilder(limits, work, memory).any().test(supported).test(slow).end().build();
    require(either.guards.has_value(), "binary alternative");
    for (const auto ground : {false, true})
        for (const auto speed : {.25, 1.})
            require(
                selectSteeringBranch(either.guards->view(), 1, 2, state(ground, speed), work).branch
                    == (ground || speed <= .5 ? 0U : 1U),
                "alternative truth table");
}
void validity() {
    TrackingResource memory;
    WorkBudget work{10000};
    const auto invalid = [](SteeringGuardBuild result) {
        require(result.status == SteeringStatus::invalidInput && !result.guards,
                "invalid syntax is not publishable");
    };
    invalid(SteeringGuardBuilder(limits, work, memory).all().test(supported).build());
    invalid(SteeringGuardBuilder(limits, work, memory).all().test(supported).end().build());
    invalid(SteeringGuardBuilder(limits, work, memory)
                .negate()
                .test(supported)
                .test(slow)
                .end()
                .build());
    invalid(SteeringGuardBuilder(limits, work, memory).end().test(supported).build());
    invalid(SteeringGuardBuilder(limits, work, memory).test({}).build());
    invalid(SteeringGuardBuilder(limits, work, memory)
                .test({SteeringSupportCondition::any, std::numeric_limits<double>::quiet_NaN()})
                .build());
    auto valid = example(work, memory);
    auto observed = state(true, 1);
    observed.velocity.x = std::numeric_limits<double>::infinity();
    require(selectSteeringBranch(valid.guards->view(), 2, 2, observed, work).status
                == SteeringStatus::invalidInput,
            "unknown observation does not mean false");
    SteeringGuardBuilder sealed(limits, work, memory);
    auto published = sealed.test(supported).build();
    sealed.test(airborne);
    invalid(sealed.build());
    require(published.guards && published.guards->view().nodes.size() == 1,
            "published data stays immutable");
}
void ownership() {
    TrackingResource memory;
    {
        std::optional<SteeringGuards> kept;
        {
            WorkBudget work{10000};
            auto made = example(work, memory);
            kept = std::move(made.guards);
        }
        require(kept && memory.live > 0, "survives builder and setup grant");
        const auto pointer = kept->view().nodes.data();
        auto shared = *kept;
        require(shared.view().nodes.data() == pointer, "copy shares program");
        kept.reset();
        WorkBudget work{10000};
        require(selectSteeringBranch(shared.view(), 2, 2, state(true, 1), work).branch == 0,
                "remaining immutable handle is valid");
        auto moved = std::move(shared);
        require(shared.view().nodes.empty() && moved.view().nodes.data() == pointer,
                "moved-from owner is empty");
    }
    require(memory.live == 0, "program and resource controller released");
}
void resources() {
    TrackingResource memory;
    std::uint64_t credits;
    std::size_t peak;
    {
        WorkBudget work{10000};
        auto result = example(work, memory);
        require(result.guards.has_value(), "resource witness");
        credits = result.statistics.work;
        peak = result.statistics.peakBytes;
        require(credits == work.used() && peak >= result.statistics.residentBytes,
                "observable requested work and memory");
        std::printf("guards nodes=5 credits=%llu peak=%zu\n",
                    static_cast<unsigned long long>(credits),
                    peak);
    }
    require(memory.live == 0, "resource witness released");
    for (unsigned shortage = 0; shortage <= 1; ++shortage) {
        {
            WorkBudget work{credits - shortage};
            auto result = example(work, memory);
            require(shortage ? result.status == SteeringStatus::workLimit && !result.guards
                             : result.status == SteeringStatus::ready && bool(result.guards),
                    "exact work boundary");
        }
        {
            WorkBudget work{10000};
            auto cap = limits;
            cap.maximumBytes = peak - shortage;
            auto result = example(work, memory, cap);
            require(shortage ? result.status == SteeringStatus::memoryLimit && !result.guards
                             : result.status == SteeringStatus::ready && bool(result.guards),
                    "exact memory peak boundary");
        }
        require(memory.live == 0, "failure is leak free");
    }
    for (unsigned kind = 0; kind < 3; ++kind) {
        auto cap = limits;
        if (kind == 0)
            cap.maximumNodes = 4;
        if (kind == 1)
            cap.maximumDepth = 2;
        if (kind == 2)
            cap.maximumConditions = 1;
        WorkBudget work{10000};
        auto result = example(work, memory, cap);
        require(result.status == SteeringStatus::termLimit && !result.guards,
                "explicit grammar caps");
    }
    memory.refuse = true;
    WorkBudget work{10000};
    require(example(work, memory).status == SteeringStatus::allocationFailure,
            "allocation failure differs from quota refusal");
    memory.refuse = false;
    for (std::size_t count : {16U, 32U}) {
        WorkBudget measured{10000};
        SteeringGuardBuilder builder({count, count, 1, 65536}, measured, memory);
        for (std::size_t i = 0; i < count; ++i)
            builder.test(supported);
        require(measured.consume(7), "shared external work");
        auto result = builder.build();
        require(result.guards && result.statistics.work == 2 * count + 2
                    && measured.used() == result.statistics.work + 7,
                "linear construction and separately debited external work");
        std::printf("guards nodes=%zu credits=%llu peak=%zu\n",
                    count,
                    static_cast<unsigned long long>(result.statistics.work),
                    result.statistics.peakBytes);
    }
    struct ReentrantResource final : std::pmr::memory_resource {
        TrackingResource& upstream;
        SteeringGuardBuilder* target{};
        explicit ReentrantResource(TrackingResource& value) : upstream(value) {}
        void* do_allocate(std::size_t bytes, std::size_t alignment) override {
            if (auto* builder = std::exchange(target, nullptr))
                builder->test(airborne);
            return upstream.allocate(bytes, alignment);
        }
        void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
            upstream.deallocate(pointer, bytes, alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return this == &other;
        }
    } reentrant(memory);
    {
        SteeringGuardBuilder builder(limits, work, reentrant);
        reentrant.target = &builder;
        auto rejected = builder.test(supported).build();
        require(rejected.status == SteeringStatus::invalidInput && !rejected.guards,
                "allocator reentrancy cannot publish partial syntax");
    }
    require(memory.live == 0, "reentrant failure releases controller and nodes");
}
void composition() {
    TrackingResource memory;
    WorkBudget work{10000};
    auto built = example(work, memory);
    require(built.guards.has_value(), "own guard program");
    std::array choices{
        SteeringComposition{.target = {{4, 0, 0}}, .linear = steeringAlgorithms::seek},
        SteeringComposition{.target = {{-4, 0, 0}}, .linear = steeringAlgorithms::seek},
        SteeringComposition{.target = {{}}, .linear = steeringAlgorithms::stop}};
    const SteeringSelection selection{{}, choices, 2, built.guards->view()};
    SteeringRegistry registry;
    SteeringSettings settings{2, 8, 0, 1, 1, 4096};
    auto forward = registry.compose(selection, state(true, 1), .25, settings, work, memory);
    auto backward = registry.compose(selection, state(false, 1), .25, settings, work, memory);
    auto stop = registry.compose(selection, state(true, .25), .25, settings, work, memory);
    require(forward.evaluation.status == SteeringStatus::ready && forward.evaluation.velocity
                && forward.evaluation.velocity->x > 0 && forward.branch == 0,
            "seek forward");
    require(backward.evaluation.status == SteeringStatus::ready && backward.evaluation.velocity
                && backward.evaluation.velocity->x < 0 && backward.branch == 1,
            "seek backward");
    require(stop.evaluation.status == SteeringStatus::ready && stop.evaluation.velocity == Vec3{}
                && stop.branch == 2,
            "explicit stop fallback");
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view name = argv[1];
        if (name == "logic")
            logic();
        else if (name == "validity")
            validity();
        else if (name == "ownership")
            ownership();
        else if (name == "resources")
            resources();
        else if (name == "composition")
            composition();
        else
            return 2;
        std::printf("guard builder %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "guard builder: %s\n", error.what());
        return 1;
    }
}
