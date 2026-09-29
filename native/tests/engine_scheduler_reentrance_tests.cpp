#include <beyond_the_stars/engine/navigation_engine_scheduler.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <string_view>
#include <utility>

#include "allocation_failure.h"
using namespace beyond_the_stars;
using engine_detail::AsyncRequestState;
using engine_detail::NavigationEngineScheduler;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void cancellation(bool all, bool noAllocation) {
    bool correct = true;
    std::size_t released = 0;
    RetainedMemoryBudget budget(65'536);
    {
        NavigationEngineScheduler scheduler(0, 16, &budget);
        std::shared_ptr<AsyncRequestState> handle;
        auto owner = std::shared_ptr<int>(new int(0), [&](int* p) {
            delete p;
            const auto state = scheduler.stats();
            correct = correct && state.queued == (all ? 0U : 1U) && handle && handle->ready();
            if (!noAllocation) {
                scheduler.cancelRequests();
                auto nested = scheduler.submit(7, [](const auto&) {});
                correct = correct && bool(nested);
                scheduler.cancelRequests();
                correct = correct && nested->ready();
                scheduler.cancelAll();
                correct = correct && scheduler.stats().queued == 0;
            }
            ++released;
        });
        handle =
            scheduler.submit(1, [retained = std::move(owner)](const auto&) { (void)retained; });
        require(handle && scheduler.submitDetached(2, [] {}), "request and maintenance accepted");
        if (noAllocation)
            allocation_failure::armPersistent();
        if (all)
            scheduler.cancelAll();
        else
            scheduler.cancelRequests();
        const bool allocated = allocation_failure::disarm();
        require(!allocated && correct && released == 1,
                "cancellation publishes before reentrant release without allocation");
        scheduler.cancelAll();
    }
    require(budget.used() == 0, "retirement buffer ledger released at destruction");
}
void admission(bool detached) {
    std::size_t failures = 0;
    for (std::size_t ordinal = 0; ordinal < 12; ++ordinal) {
        std::size_t released = 0;
        RetainedMemoryBudget budget(65'536);
        {
            NavigationEngineScheduler scheduler(0, 16, &budget);
            auto owner = std::shared_ptr<int>(new int(0), [&](int* p) {
                delete p;
                static_cast<void>(scheduler.stats());
                ++released;
            });
            std::function<void(const std::shared_ptr<AsyncRequestState>&)> task;
            std::function<void()> maintenance;
            std::array<std::size_t, 128> capture{};
            if (detached)
                maintenance = [retained = std::move(owner), capture] {
                    (void)retained;
                    (void)capture;
                };
            else
                task = [retained = std::move(owner), capture](const auto&) {
                    (void)retained;
                    (void)capture;
                };
            bool threw = false, accepted = false;
            allocation_failure::arm(ordinal);
            try {
                if (detached)
                    accepted = scheduler.submitDetached(1, std::move(maintenance));
                else
                    accepted = bool(scheduler.submit(1, std::move(task)));
            } catch (const std::bad_alloc&) {
                threw = true;
            }
            const bool injected = allocation_failure::disarm();
            failures += injected ? 1U : 0U;
            const auto stats = scheduler.stats();
            require(threw == injected && accepted != threw && stats.queued == (threw ? 0U : 1U)
                        && stats.submitted == (threw ? 0U : 1U),
                    "atomic metadata on admission refusal");
            if (threw)
                require(released == 1, "refused owner destroyed outside lock");
            scheduler.cancelAll();
            require(released == 1, "one final release");
        }
        require(budget.used() == 0, "refused admission leaves no retained ledger charge");
    }
    require(failures >= (detached ? 2U : 5U), "sweep covers retirement and heap admission");
}
struct CopyObservation {
    NavigationEngineScheduler* owner{};
    std::atomic_size_t copies, calls;
};
struct SmallCallable {
    CopyObservation* observation;
    explicit SmallCallable(CopyObservation& value) : observation(&value) {}
    SmallCallable(const SmallCallable& other) noexcept : observation(other.observation) {
        static_cast<void>(observation->owner->stats());
        ++observation->copies;
    }
    ~SmallCallable() = default;
    SmallCallable& operator=(const SmallCallable&) = default;
    SmallCallable(SmallCallable&&) noexcept = default;
    SmallCallable& operator=(SmallCallable&&) noexcept = default;
    void operator()() const {
        ++observation->calls;
    }
    void operator()(const std::shared_ptr<AsyncRequestState>& request) const {
        ++observation->calls;
        request->complete({});
    }
};
void smallCallable(bool detached, bool worker) {
    RetainedMemoryBudget budget(65'536);
    CopyObservation observation;
    {
        NavigationEngineScheduler scheduler(worker ? 1U : 0U, 16, &budget);
        observation.owner = &scheduler;
        if (detached) {
            std::function<void()> task{SmallCallable{observation}};
            require(scheduler.submitDetached(1, std::move(task)), "small maintenance accepted");
        } else {
            std::function<void(const std::shared_ptr<AsyncRequestState>&)> task{
                SmallCallable{observation}};
            const auto request = scheduler.submit(1, std::move(task));
            require(bool(request), "small request accepted");
            if (worker)
                require(request->waitFor(std::chrono::seconds(2)),
                        "small callable worker completed");
        }
        // Force heap ordering and extraction, not only initial insertion.
        require(scheduler.submitDetached(3, [] {}), "heap ordering fixture");
        scheduler.cancelRequests();
        scheduler.cancelAll();
        require(observation.copies > 0, "host copy constructor actually exercised");
        require(observation.calls == (worker ? 1U : 0U), "correct retained callable executed");
    }
    require(budget.used() == 0, "stable callable and queue storage release ledger charges");
}
} // namespace
int main(int argc, char** argv) {
    try {
        require(argc == 2, "one case per process");
        const std::string_view mode{argv[1]};
        if (mode == "copy-request")
            smallCallable(false, false);
        else if (mode == "copy-detached")
            smallCallable(true, false);
        else if (mode == "copy-worker")
            smallCallable(false, true);
        else if (mode == "all")
            cancellation(true, false);
        else if (mode == "requests")
            cancellation(false, false);
        else if (mode == "allocation-free") {
            cancellation(false, true);
            cancellation(true, true);
        } else if (mode == "admission")
            admission(false);
        else if (mode == "detached-admission")
            admission(true);
        else
            throw std::runtime_error("unknown case");
        std::cout << mode << " Engine scheduler ownership passed\n";
        return 0;
    } catch (const std::exception& error) {
        static_cast<void>(allocation_failure::disarm());
        std::cerr << error.what() << '\n';
        return 1;
    }
}
