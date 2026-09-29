#include <beyond_the_stars/engine/agents/destination_queue.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_scheduler.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/scheduling/priority_work_queue.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "allocation_failure.h"

namespace {
using namespace beyond_the_stars;
using engine_detail::AsyncRequestState;
using engine_detail::NavigationEngineScheduler;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

struct Work {
    int priority{};
    std::uint64_t sequence{};
    std::function<void()> task;
};

bool allocationFreePop() {
    runtime_detail::PriorityWorkQueue<Work> queue;
    std::array<std::size_t, 128> capture{};
    std::size_t executed = 0;
    for (const auto sequence : {3U, 0U, 2U, 1U})
        queue.push({sequence == 2 ? 4 : 1, sequence, [capture, &executed] {
                        executed += 1 + capture[0];
                    }});
    const std::array<std::uint64_t, 4> expected{2, 0, 1, 3};
    bool ordered = true;
    allocation_failure::arm(0);
    for (const auto sequence : expected) {
        auto work = queue.pop();
        ordered &= work.sequence == sequence;
        work.task();
    }
    const bool allocated = allocation_failure::disarm();
    return require(!allocated && ordered && executed == 4 && queue.empty(),
                   "heap removal must move large captures without allocating and retain order");
}

bool allocationFreeSelectiveCancellation() {
    runtime_detail::PriorityWorkQueue<Work> queue;
    std::array<std::size_t, 128> capture{};
    std::size_t executed = 0;
    for (std::uint64_t sequence = 0; sequence < 7; ++sequence)
        queue.push({sequence == 5 ? 4 : 1, sequence, [capture, &executed] {
                        executed += 1 + capture[0];
                    }});
    std::vector<Work> retired;
    const auto selected = [](const Work& work) noexcept { return work.sequence % 2 == 0; };
    if (!require(!queue.extractIf(selected, retired) && queue.size() == 7,
                 "insufficient retirement capacity preserves every queued owner"))
        return false;
    retired.reserve(7);
    allocation_failure::arm(0);
    const bool extracted = queue.extractIf(selected, retired);
    const auto removed = retired.size();
    bool ordered = true;
    for (const auto sequence : {5U, 1U, 3U}) {
        if (queue.empty()) {
            ordered = false;
            break;
        }
        auto work = queue.pop();
        ordered &= work.sequence == sequence;
        work.task();
    }
    const bool allocated = allocation_failure::disarm();
    return require(!allocated && extracted && removed == 4 && ordered && executed == 3
                       && queue.empty(),
                   "selective cancellation must keep survivor priority/FIFO without allocations");
}

bool cancellationPolicies() {
    RetainedMemoryBudget budget(65'536);
    NavigationEngineScheduler scheduler(0, 16, &budget);
    const auto first = scheduler.submit(1, [](const auto&) {});
    const bool detached = scheduler.submitDetached(5, [] {});
    const auto second = scheduler.submit(2, [](const auto&) {});
    if (!first || !second || !detached || !second->cancel())
        return false;
    auto pressure = budget.tryReserve(budget.maximum() - budget.used());
    allocation_failure::arm(0);
    scheduler.cancelRequests();
    scheduler.cancelRequests();
    const bool allocated = allocation_failure::disarm();
    const auto stats = scheduler.stats();
    if (!require(pressure && !allocated && stats.queued == 1 && stats.cancelled == 2
                     && first->cancelled() && first->ready() && second->ready(),
                 "request-only cancellation must retain maintenance and count each removal once"))
        return false;
    pressure.reset();
    const auto retry = scheduler.submit(1, [](const auto&) {});
    scheduler.cancelAll();
    return require(
        retry && retry->cancelled() && scheduler.stats().queued == 0
            && scheduler.stats().cancelled == 4,
        "shutdown must discard remaining maintenance, and cancelled capacity must be reusable");
}

bool submissionFailures() {
    std::size_t failures = 0;
    for (std::size_t ordinal = 0; ordinal < 10; ++ordinal) {
        RetainedMemoryBudget budget(65'536);
        {
            // No workers: all failure points are deterministic, including the map and heap.
            NavigationEngineScheduler scheduler(0, 16, &budget);
            std::shared_ptr<AsyncRequestState> request;
            bool threw = false;
            allocation_failure::arm(ordinal);
            try {
                request = scheduler.submit(1, [](const auto&) {});
            } catch (const std::bad_alloc&) {
                threw = true;
            }
            const bool injected = allocation_failure::disarm();
            failures += injected ? 1 : 0;
            const auto stats = scheduler.stats();
            if (!require(
                    injected == threw && stats.queued == (threw ? 0 : 1)
                        && stats.submitted == (threw ? 0 : 1),
                    "rejected submission must leave neither a queued task nor a submitted count"))
                return false;
            if (threw)
                request = scheduler.submit(1, [](const auto&) {});
            allocation_failure::arm(0);
            scheduler.cancelAll();
            const bool cleanupAllocated = allocation_failure::disarm();
            if (!require(!cleanupAllocated && request && request->ready() && request->cancelled()
                             && scheduler.stats().queued == 0,
                         "retry and cancellation must remain usable after every injected failure"))
                return false;
        }
        if (!require(budget.used() == 0, "scheduler teardown must release failed/prepared storage"))
            return false;
    }
    std::cout << failures << " submission allocation failures verified\n";
    // MSVC allocates the initial hash buckets during construction; libstdc++ defers them.
    return require(failures >= 4, "fault sweep must reach request, token, map node and heap");
}

bool pressureAndLifetime() {
    RetainedMemoryBudget budget(65'536);
    std::shared_ptr<AsyncRequestState> request;
    std::shared_ptr<const std::atomic_bool> token;
    {
        NavigationEngineScheduler scheduler(0, 16, &budget);
        request = scheduler.submit(1, [](const auto&) {});
        token = request->cancellationFlag();
        const auto before = budget.used();
        auto pressure = budget.tryReserve(budget.maximum() - before);
        bool refused = false;
        try {
            static_cast<void>(scheduler.submit(2, [](const auto&) {}));
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        if (!require(pressure && refused && scheduler.stats().queued == 1
                         && scheduler.stats().submitted == 1 && budget.used() == budget.maximum(),
                     "shared pressure must reject a new request without damaging the old request"))
            return false;
        scheduler.cancelAll();
        pressure.reset();
        if (!require(scheduler.submitDetached(1, [] {}), "detached job must retry after pressure"))
            return false;
    }
    if (!require(request->cancelled() && token->load() && budget.used() > 0,
                 "request and token must retain admission after scheduler teardown"))
        return false;
    const auto held = budget.used();
    request.reset();
    if (!require(budget.used() > 0 && budget.used() < held,
                 "independently retained cancellation token must keep only its own allocation"))
        return false;
    token.reset();
    if (!require(budget.used() == 0, "last token release must return the exact charge"))
        return false;

    // A detached job has no request allocation; its heap storage must still be admitted.
    NavigationEngineScheduler scheduler(0, 16, &budget);
    auto pressure = budget.tryReserve(budget.maximum() - budget.used());
    bool refused = false;
    try {
        static_cast<void>(scheduler.submitDetached(1, [] {}));
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        refused = true;
    }
    return require(pressure && refused && budget.used() == budget.maximum()
                       && scheduler.stats().submitted == 0,
                   "detached maintenance must not bypass queue admission");
}

bool workerFailures() {
    RetainedMemoryBudget budget(65'536);
    {
        NavigationEngineScheduler scheduler(1, 16, &budget);
        for (int mode = 0; mode < 3; ++mode) {
            auto request = scheduler.submit(1, [mode](const auto&) {
                if (mode == 0)
                    throw std::bad_alloc{};
                if (mode == 1)
                    throw foundation_detail::MemoryBudgetExceeded{};
                std::runtime_error failure(
                    "long asynchronous exception message exceeding small string capacity");
                allocation_failure::arm(0);
                throw std::runtime_error(failure);
            });
            if (!request || !request->waitFor(std::chrono::seconds(5)))
                return require(false, "allocation failure must always complete the request");
            const auto result = request->result();
            if (!require(
                    result && result->status == NavigationEngineStatus::budgetExceeded
                        && result->pathStatus == PathStatus::budgetExceeded,
                    "allocation failures, including diagnostic allocation, need typed completion"))
                return false;
        }
        auto retry = scheduler.submit(1, [](const auto& request) {
            static_cast<void>(allocation_failure::disarm());
            request->complete({NavigationEngineStatus::success, 1, PathStatus::success, {}});
        });
        if (!require(retry && retry->waitFor(std::chrono::seconds(5)) && retry->result()
                         && static_cast<bool>(*retry->result()),
                     "worker must continue processing after allocation failures"))
            return false;
    }
    return require(budget.used() == 0, "joined workers must return all admitted scheduler storage");
}

bool destinationAdmission() {
    NavigationEngineSettings settings;
    settings.maximumRetainedBytes = 65'536;
    NavigationEngine engine(settings);
    const auto agent = engine.createAgent();
    if (!agent)
        return false;
    const auto before = engine.runtimeStats().retainedPayloadBytes;
    bool refused = false;
    std::size_t inserted = 0;
    try {
        for (; inserted < 8192; ++inserted)
            if (!engine.appendDestination(*agent, {1, 2, 3}))
                return false;
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    const auto full = engine.runtimeStats().retainedPayloadBytes;
    return require(refused && inserted > 0 && full > before && full <= settings.maximumRetainedBytes
                       && engine.cancel(*agent) && engine.appendDestination(*agent, {4, 5, 6})
                       && engine.destroyAgent(*agent),
                   "Engine waypoint blocks/map must be admitted and reusable after cancellation");
}

bool destinationOwnership() {
    // libc++ uses a roughly 4 KiB deque block plus its map for even one destination.
    // Admit the small fixtures on each STL; the 1024-point payload still exceeds 8 KiB.
    constexpr std::size_t queueBudget = 8192;
    RetainedMemoryBudget first(queueBudget), second(queueBudget);
    std::optional<runtime_detail::DestinationQueue> a(std::in_place, &first);
    std::optional<runtime_detail::DestinationQueue> b(std::in_place, &second);
    const std::array<Vec3, 2> original{{{1, 2, 3}, {4, 5, 6}}};
    const std::vector<Vec3> oversized(1024, Vec3{7, 8, 9});
    if (!a->reset(original) || !b->append({10, 11, 12}))
        return false;
    const auto before = first.used();
    bool refused = false;
    try {
        static_cast<void>(a->reset(oversized));
    } catch (const std::bad_alloc&) {
        refused = true;
    }
    const auto* originalHead = a->current();
    if (!require(refused && first.used() == before && a->size() == 2 && originalHead
                     && originalHead->x == 1,
                 "denied destination reset must preserve contents and retire all staging storage"))
        return false;
    allocation_failure::arm(0);
    a->swap(*b);
    const bool allocated = allocation_failure::disarm();
    const auto* firstHead = a->current();
    const auto* secondHead = b->current();
    if (!require(!allocated && firstHead && secondHead && firstHead->x == 10 && secondHead->x == 1,
                 "queue publication must exchange ownership without allocation"))
        return false;
    a.reset();
    if (!require(second.used() == 0 && first.used() == before,
                 "swapping queues must move their ledger with the storage"))
        return false;
    b.reset();
    if (!require(first.used() == 0, "the last queue owner must release every admitted block"))
        return false;
    {
        RetainedMemoryBudget temporary(queueBudget);
        a.emplace(&temporary);
        if (!a->append({1, 2, 3}))
            return false;
    }
    a.reset(); // The allocator owns the atomic ledger state, never this expired facade.
    return true;
}

bool partialWorkerConstruction() {
    std::size_t failures = 0;
    for (std::size_t ordinal = 0; ordinal < 12; ++ordinal) {
        RetainedMemoryBudget budget(65'536);
        bool threw = false;
        allocation_failure::arm(ordinal);
        try {
            NavigationEngineScheduler scheduler(3, 16, &budget);
        } catch (const std::bad_alloc&) {
            threw = true;
        }
        const bool injected = allocation_failure::disarm();
        failures += injected ? 1 : 0;
        if (!require(
                injected == threw && budget.used() == 0,
                "partially constructed worker pools must join before their state is destroyed"))
            return false;
    }
    return require(failures >= 4, "constructor sweep must exercise partially started workers");
}
} // namespace

int main() try {
    const bool ok = allocationFreePop() && allocationFreeSelectiveCancellation()
                    && cancellationPolicies() && submissionFailures() && pressureAndLifetime()
                    && workerFailures() && partialWorkerConstruction() && destinationAdmission()
                    && destinationOwnership();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
} catch (const std::exception& error) {
    static_cast<void>(allocation_failure::disarm());
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
}
