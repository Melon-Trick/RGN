#include <rgn/framework/concurrency/atomic_shared_ptr.h>
#include <rgn/framework/concurrency/scoped_workers.h>
#include <rgn/framework/dispatch/static_algorithm_table.h>
#include <rgn/framework/execution/cooperative_control.h>
#include <rgn/framework/identity/typed_identifier.h>
#include <rgn/framework/math/binary64_exact_sum.h>
#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/peak_budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/framework/registry/generational_handle.h>
#include <rgn/framework/registry/slot_generation.h>
#include <rgn/framework/registry/slot_registry.h>
#include <rgn/framework/scheduling/priority_work_queue.h>

#include <array>
#include <atomic>
#include <cfenv>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "assignment_cycle_floor_fixture.h"
#include "binary64_interval_fixture.h"
#include "cbs_integral_clique_floor_fixture.h"
#include "framework_integral_order_fixture.h"
#include "framework_upper_bound_fixture.h"
#include "framework_word_storage_fixture.h"
#include "free_column_assignment_fixture.h"
#include "linear_assignment_fixture.h"
#include "projected_line_separation_fixture.h"
#include "timed_separation_fixture.h"
#include "triangle_free_cycle_fixture.h"
#include "unsigned_word_pair_fixture.h"
#include "zero_delta_assignment_fixture.h"

namespace {
using namespace rgn;
void exactSumContracts() {
    const double tiny = std::numeric_limits<double>::denorm_min();
    const double largest = std::numeric_limits<double>::max();
    struct Pair {
        double left, right;
        std::optional<double> expected;
    };
    const std::array<Pair, 13> pairs{{{0., 0., 0.},
                                      {-0., 1., 1.},
                                      {.125, .25, .375},
                                      {.1, .1, .2},
                                      {tiny, tiny, tiny * 2},
                                      {largest, 0., largest},
                                      {std::ldexp(1., 50), .25, 0x1.0000000000001p50},
                                      {std::ldexp(1., 50), .3, std::nullopt},
                                      {std::ldexp(1., 50), .2, std::nullopt},
                                      {1., std::ldexp(1., 100), std::nullopt},
                                      {1., std::ldexp(1., -100), std::nullopt},
                                      {.1, .2, std::nullopt},
                                      {largest, largest, std::nullopt}}};
    std::fenv_t environment{};
    if (std::fegetenv(&environment) != 0)
        throw std::runtime_error("floating environment unavailable");
    try {
        for (const int mode : {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
            if (std::fesetround(mode) != 0)
                throw std::runtime_error("rounding mode unavailable");
            for (const auto& pair : pairs) {
                const auto sum = framework_detail::exactNonnegativeSum(pair.left, pair.right);
                const auto reversed = framework_detail::exactNonnegativeSum(pair.right, pair.left);
                if (sum != pair.expected || reversed != pair.expected || std::fegetround() != mode)
                    throw std::runtime_error("exact binary64 sum or rounding preservation failed");
            }
            for (const double invalid : {-1.,
                                         std::numeric_limits<double>::infinity(),
                                         std::numeric_limits<double>::quiet_NaN()})
                if (framework_detail::exactNonnegativeSum(invalid, 1.)
                    || framework_detail::exactNonnegativeSum(1., invalid))
                    throw std::runtime_error("invalid exact sum operand accepted");
        }
    } catch (...) {
        static_cast<void>(std::fesetenv(&environment));
        throw;
    }
    static_cast<void>(std::fesetenv(&environment));
    std::cout << "exact_nonnegative_sum_cases=104 invalid_cases=24 rounding_modes=4\n";
}

void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

class RefusingResource final : public std::pmr::memory_resource {
    void* do_allocate(std::size_t, std::size_t) override {
        throw std::bad_alloc{};
    }
    void do_deallocate(void*, std::size_t, std::size_t) override {}
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};

void memoryContracts() {
    RetainedMemoryBudget budget(4096);
    RefusingResource upstream;
    foundation_detail::BudgetMemoryResource resource(
        budget, foundation_detail::BudgetMemoryResource::Reclamation::forbidden, &upstream);
    bool refused = false;
    try {
        static_cast<void>(resource.allocate(64));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    require(refused && budget.used() == 0, "upstream refusal rolls admission back");
    auto retained =
        std::allocate_shared<int>(foundation_detail::SharedBudgetAllocator<int>(&budget), 7);
    std::weak_ptr<int> weak = retained;
    retained.reset();
    require(weak.expired() && budget.used() > 0, "weak owner retains the control-block charge");
    weak.reset();
    require(budget.used() == 0, "last owner releases every retained byte");
}

void peakMemoryContracts() {
    RetainedMemoryBudget budget(96);
    foundation_detail::BudgetMemoryResource admitted(budget);
    std::size_t peak = 3;
    foundation_detail::PeakBudgetMemoryResource measured(admitted, budget, peak);
    std::pmr::memory_resource& port = measured;
    require(port.is_equal(port) && !port.is_equal(admitted),
            "PMR equality preserves resource identity");
    {
        std::pmr::vector<std::byte> payload(&port);
        payload.reserve(16);
        payload.reserve(64);
        require(budget.used() == 64 && peak == 80, "peak samples old/new storage before release");
        bool refused = false;
        try {
            payload.reserve(128);
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        require(refused && budget.used() == 64 && peak == 80 && payload.capacity() == 64,
                "refused growth preserves allocation, ledger and peak");
    }
    require(budget.used() == 0 && peak == 80, "deallocation releases charge but retains peak");
    RefusingResource refusing;
    foundation_detail::BudgetMemoryResource refusedSource(
        budget, foundation_detail::BudgetMemoryResource::Reclamation::forbidden, &refusing);
    foundation_detail::PeakBudgetMemoryResource failed(refusedSource, budget, peak);
    bool rejected = false;
    try {
        static_cast<void>(failed.allocate(32, 256));
    } catch (const std::bad_alloc&) {
        rejected = true;
    }
    require(rejected && budget.used() == 0 && peak == 80,
            "upstream failure is not a measured peak");
    auto* aligned = port.allocate(32, 256);
    require(reinterpret_cast<std::uintptr_t>(aligned) % 256 == 0 && budget.used() == 32
                && peak == 80,
            "peak adapter forwards over-alignment without metadata or another charge");
    port.deallocate(aligned, 32, 256);
    require(budget.used() == 0, "aligned allocation releases its exact charge");
}

void workerContracts() {
    std::atomic_size_t cursor{};
    std::array<std::atomic_uint, 100> visits{};
    foundation_detail::consumeWithWorkers(4, [&]() noexcept {
        for (;;) {
            const auto index = cursor.fetch_add(1);
            if (index >= visits.size())
                return;
            visits[index].fetch_add(1);
        }
    });
    for (const auto& count : visits)
        require(count.load() == 1, "workers join and consume each task exactly once");
}

struct TestOwner {};
using Identifier = NavigationIdentifier<TestOwner>;
static_assert(Identifier::fromValue(42).value() == 42);
static_assert(!Identifier::fromName("").valid());

void executionContracts() {
    using namespace execution_detail;
    using Clock = std::chrono::steady_clock;
    auto caller = std::make_shared<std::atomic_bool>(false);
    auto outer = std::make_shared<std::atomic_bool>(false);
    auto inner = std::make_shared<std::atomic_bool>(false);
    std::vector<CancellationSignal> signals;
    retainCancellationSignal(signals, {});
    retainCancellationSignal(signals, outer);
    retainCancellationSignal(signals, outer);
    retainCancellationSignal(signals, inner);
    require(signals.size() == 2 && signals[0] == outer && signals[1] == inner,
            "nested runtimes preserve distinct signals and insertion order");
    signals.push_back({}); // Public owners may contain null slots; polling tolerates them.
    const CancellationView view{caller.get(), signals};
    require(caller.use_count() == 1 && outer.use_count() == 2 && inner.use_count() == 2,
            "polling view must not acquire signal ownership");
    require(interruption(view, Clock::time_point::max()) == Interruption::none,
            "inactive sources and unlimited deadline keep execution active");
    require(interruption(view, Clock::time_point::min()) == Interruption::timedOut,
            "an expired deadline interrupts active work");
    for (const auto& signal : {caller, outer, inner}) {
        signal->store(true, std::memory_order_relaxed);
        require(view.requested()
                    && interruption(view, Clock::time_point::min()) == Interruption::cancelled,
                "every source cancels and cancellation wins over the deadline");
        signal->store(false, std::memory_order_relaxed);
    }
    require(!view.requested() && !CancellationView{}.requested(),
            "polling reads current values and accepts an empty view");
}

struct Work {
    int priority{};
    std::uint64_t sequence{};
};

void schedulingContracts() {
    runtime_detail::PriorityWorkQueue<Work> queue;
    queue.push({1, 0});
    queue.push({3, 2});
    queue.push({3, 1});
    std::vector<Work> retired;
    const auto lowerPriority = [](const Work& work) noexcept { return work.priority == 1; };
    require(!queue.extractIf(lowerPriority, retired) && queue.size() == 3 && retired.empty(),
            "retirement refusal preserves queued work");
    retired.reserve(1);
    require(queue.extractIf(lowerPriority, retired) && retired.front().sequence == 0,
            "preadmitted retirement transfers selected work");
    require(queue.pop().sequence == 1, "equal priorities preserve submission order");
    const auto remaining = queue.takeAll();
    require(queue.empty() && remaining.size() == 1 && remaining.front().sequence == 2,
            "shutdown transfers remaining ownership");
}

void registryContracts() {
    using Handle = GenerationalHandle<TestOwner>;
    registry_detail::SlotRegistry<std::shared_ptr<int>, Handle> registry;
    auto old = registry.insert(std::make_shared<int>(1));
    require(old && registry.erase(*old), "generic registry accepts a host-owned tag");
    auto current = registry.insert(std::make_shared<int>(2));
    require(current && !registry.contains(*old) && registry.contains(*current),
            "reused slots reject stale handles");
    auto generation = std::numeric_limits<std::uint32_t>::max();
    require(!foundation_detail::retireSlotGeneration(generation) && generation == 0,
            "saturated generations retire without wrapping");
    require(!foundation_detail::retireSlotGeneration(generation), "retirement is permanent");
}

enum class Choice {
    first,
    second
};
constexpr foundation_detail::StaticAlgorithmTable<Choice, int, 2> strategies(std::array{
    std::pair{Choice::second, 2}, std::pair{Choice::first, 1}});
static_assert(*strategies.find(Choice::first) == 1);
static_assert(strategies.find(static_cast<Choice>(2)) == nullptr);
} // namespace

int main() {
    try {
        framework_test::binary64_interval::verify();
        framework_test::timed_separation::verify();
        framework_test::projected_line::verify();
        rgn_test::ordered_upper_bound::verify();
        framework_test::linear_assignment::verify();
        framework_test::zero_delta_assignment::verify();
        framework_test::free_column_assignment::verify();
        assignment_cycle_test::verify();
        framework_test::triangle_free_cycle::verify();
        memoryContracts();
        rgn_test::word_storage::verify();
        framework_test::unsigned_word_pair::verify();
        cbs_test::integral_clique_floor::verify();
        rgn_test::integral_order::verify();
        peakMemoryContracts();
        workerContracts();
        schedulingContracts();
        executionContracts();
        registryContracts();
        exactSumContracts();
        foundation_detail::AtomicSharedPtr<const int> snapshot(std::make_shared<const int>(3));
        auto old = snapshot.load();
        snapshot.store(std::make_shared<const int>(4));
        require(*old == 3 && *snapshot.load() == 4, "publication preserves retained snapshots");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
