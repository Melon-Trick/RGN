#include <beyond_the_stars/navigation/navigation.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class BlockingObserver final : public beyond_the_stars::NavigationQueryObserver {
public:
    void expanded(beyond_the_stars::VolumeId, beyond_the_stars::Int3, float) noexcept override {
        std::unique_lock lock(mutex_);
        entered_ = true;
        changed_.notify_all();
        changed_.wait(lock, [this] { return released_; });
    }

    [[nodiscard]] bool waitUntilEntered(std::chrono::milliseconds timeout) {
        std::unique_lock lock(mutex_);
        return changed_.wait_for(lock, timeout, [this] { return entered_; });
    }

    void release() noexcept {
        {
            std::lock_guard lock(mutex_);
            released_ = true;
        }
        changed_.notify_all();
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    bool entered_{};
    bool released_{};
};

std::shared_ptr<const beyond_the_stars::NavigationSnapshot> makeSnapshot() {
    using namespace beyond_the_stars;
    const auto built =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {32.0F, 8.0F, 8.0F}}, {1.0F, 0.0F, 65'536});
    if (!built)
        return {};
    VolumeRegistry registry;
    if (!registry.registerVolume(built.volume))
        return {};
    return registry.captureSnapshot();
}

beyond_the_stars::AsyncNavigationQuery
makeQuery(const std::shared_ptr<const beyond_the_stars::NavigationSnapshot>& snapshot,
          int priority = 0) {
    beyond_the_stars::AsyncNavigationQuery query;
    query.snapshot = snapshot;
    query.start = {1.5F, 3.5F, 3.5F};
    query.goal = {30.5F, 3.5F, 3.5F};
    query.priority = priority;
    query.maximumRuntime = std::chrono::seconds(2);
    return query;
}

std::vector<beyond_the_stars::NavigationQueryId>
startedQueries(const std::vector<beyond_the_stars::NavigationEvent>& events) {
    using namespace beyond_the_stars;
    std::vector<NavigationQueryId> started;
    for (const NavigationEvent& event : events) {
        const auto* query = std::get_if<NavigationQueryEvent>(&event.payload);
        if (query && query->phase == NavigationQueryEventPhase::started)
            started.push_back(query->query);
    }
    return started;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const auto snapshot = makeSnapshot();
    if (!snapshot)
        return EXIT_FAILURE;

    auto events = std::make_shared<NavigationEventStream>();
    NavigationQueryScheduler scheduler({1, 3}, events);

    const auto invalid = scheduler.submit({});
    ok &= require(!invalid.valid() && invalid.ready() && scheduler.stats().rejected == 1,
                  "invalid submissions must be rejected and counted");

    auto callerCancellation = std::make_shared<std::atomic_bool>(true);
    auto preCancelledQuery = makeQuery(snapshot);
    preCancelledQuery.options.execution.cancellationFlag = callerCancellation;
    const auto preCancelled = scheduler.submit(std::move(preCancelledQuery));
    ok &= require(preCancelled.waitFor(std::chrono::seconds{3})
                      && preCancelled.state() == NavigationQueryState::cancelled,
                  "a caller cancellation raised before execution must be preserved");

    auto callerDeadlineQuery = makeQuery(snapshot);
    callerDeadlineQuery.options.execution.deadline =
        std::chrono::steady_clock::now() - std::chrono::milliseconds{1};
    const auto callerDeadline = scheduler.submit(std::move(callerDeadlineQuery));
    ok &= require(callerDeadline.waitFor(std::chrono::seconds{3})
                      && callerDeadline.state() == NavigationQueryState::timedOut,
                  "the scheduler runtime budget must not overwrite an earlier caller deadline");

    auto liveCallerCancellation = std::make_shared<std::atomic_bool>(false);
    auto callerCancellationBlocker = std::make_shared<BlockingObserver>();
    auto liveCallerCancellationQuery = makeQuery(snapshot);
    liveCallerCancellationQuery.options.execution.cancellationFlag = liveCallerCancellation;
    liveCallerCancellationQuery.options.execution.observer = callerCancellationBlocker;
    const auto cancelledWhileRunning = scheduler.submit(std::move(liveCallerCancellationQuery));
    ok &= require(cancelledWhileRunning.valid()
                      && callerCancellationBlocker->waitUntilEntered(std::chrono::seconds{2}),
                  "caller-cancellation fixture must enter the running query");
    liveCallerCancellation->store(true, std::memory_order_relaxed);
    callerCancellationBlocker->release();
    ok &= require(
        cancelledWhileRunning.waitFor(std::chrono::seconds{3})
            && cancelledWhileRunning.state() == NavigationQueryState::cancelled,
        "caller cancellation raised during execution must remain composed with the scheduler");
    static_cast<void>(events->drain());

    auto blocker = std::make_shared<BlockingObserver>();
    auto blockingQuery = makeQuery(snapshot);
    blockingQuery.options.execution.observer = blocker;
    const auto blocking = scheduler.submit(std::move(blockingQuery));
    ok &= require(blocking.valid() && blocker->waitUntilEntered(std::chrono::seconds{2}),
                  "the single worker must enter the blocking fixture query");

    const auto low = scheduler.submit(makeQuery(snapshot, 0));
    const auto highFirst = scheduler.submit(makeQuery(snapshot, 10));
    const auto highSecond = scheduler.submit(makeQuery(snapshot, 10));
    const auto overflow = scheduler.submit(makeQuery(snapshot, 20));
    ok &= require(low.valid() && highFirst.valid() && highSecond.valid() && !overflow.valid(),
                  "queue capacity must reject excess work without disturbing queued work");

    blocker->release();
    ok &= require(
        blocking.waitFor(std::chrono::seconds{3}) && highFirst.waitFor(std::chrono::seconds{3})
            && highSecond.waitFor(std::chrono::seconds{3}) && low.waitFor(std::chrono::seconds{3}),
        "all accepted priority fixtures must complete");

    const auto firstBatchStarts = startedQueries(events->drain());
    const std::vector<NavigationQueryId> expectedStarts{
        blocking.id(), highFirst.id(), highSecond.id(), low.id()};
    ok &= require(firstBatchStarts == expectedStarts,
                  "higher priorities must run first and equal priorities must remain FIFO");

    auto timeoutBlocker = std::make_shared<BlockingObserver>();
    auto secondBlockingQuery = makeQuery(snapshot);
    secondBlockingQuery.options.execution.observer = timeoutBlocker;
    const auto secondBlocking = scheduler.submit(std::move(secondBlockingQuery));
    ok &=
        require(secondBlocking.valid() && timeoutBlocker->waitUntilEntered(std::chrono::seconds{2}),
                "queue-timeout fixture must occupy the worker");

    auto expiringQuery = makeQuery(snapshot, 100);
    expiringQuery.maximumQueueWait = std::chrono::milliseconds{2};
    const auto expiring = scheduler.submit(std::move(expiringQuery));
    std::this_thread::sleep_for(std::chrono::milliseconds{10});
    timeoutBlocker->release();
    ok &= require(
        secondBlocking.waitFor(std::chrono::seconds{3}) && expiring.waitFor(std::chrono::seconds{3})
            && expiring.state() == NavigationQueryState::timedOut && expiring.result().has_value()
            && expiring.result()->status == PathStatus::timedOut,
        "queries must expire before execution when their queue budget is spent");

    const auto finalStats = scheduler.stats();
    ok &= require(finalStats.queued == 0 && finalStats.running == 0 && finalStats.submitted == 9
                      && finalStats.completed == 9 && finalStats.cancelled == 2
                      && finalStats.timedOut == 2 && finalStats.rejected == 2
                      && finalStats.queueHighWatermark == 3,
                  "scheduler metrics must consistently cover every lifecycle outcome");

    scheduler.shutdown();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
