#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/scheduling/query/navigation_query_control_block.h>
#include <beyond_the_stars/engine/scheduling/query/navigation_query_executor.h>
#include <beyond_the_stars/engine/scheduling/query/navigation_query_metrics.h>
#include <beyond_the_stars/engine/scheduling/query/navigation_query_queue.h>
#include <beyond_the_stars/engine/scheduling/query/scheduled_navigation_query.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

namespace beyond_the_stars {

struct NavigationQueryScheduler::Implementation {
    Implementation(NavigationQuerySchedulerSettings selectedSettings,
                   std::shared_ptr<NavigationEventSink> selectedEvents)
        : settings(selectedSettings), events(std::move(selectedEvents)) {
        workers.reserve(settings.workerCount);
        for (std::size_t index = 0; index < settings.workerCount; ++index) {
            workers.emplace_back([this](std::stop_token token) { run(token); });
        }
    }

    ~Implementation() {
        stop();
    }

    Implementation(const Implementation&) = delete;
    Implementation& operator=(const Implementation&) = delete;
    Implementation(Implementation&&) = delete;
    Implementation& operator=(Implementation&&) = delete;

    [[nodiscard]] std::shared_ptr<runtime_detail::NavigationQueryControlBlock>
    submit(AsyncNavigationQuery query) {
        if (!query.snapshot || !query.start.finite() || !query.goal.finite()
            || query.maximumQueueWait.count() < 0 || query.maximumRuntime.count() < 0) {
            recordRejection(PathStatus::invalidRequest);
            return std::make_shared<runtime_detail::NavigationQueryControlBlock>();
        }

        std::shared_ptr<runtime_detail::NavigationQueryControlBlock> control;
        runtime_detail::ScheduledNavigationQuery scheduled{
            query.priority, 0, std::move(query), {}, std::chrono::steady_clock::now()};
        bool rejected{};
        {
            std::lock_guard lock(mutex);
            if (stopping || queue.atCapacity(settings.maximumQueuedQueries)) {
                metrics.recordRejection();
                rejected = true;
            } else {
                control = std::make_shared<runtime_detail::NavigationQueryControlBlock>(
                    nextId, NavigationQueryState::queued);
                scheduled.sequence = nextSequence;
                scheduled.control = control;
                queue.push(std::move(scheduled));
                ++nextId;
                ++nextSequence;
                metrics.recordSubmission(queue.pendingCount());
            }
        }

        if (rejected) {
            emitQuery(0, NavigationQueryEventPhase::rejected, PathStatus::budgetExceeded);
            return std::make_shared<runtime_detail::NavigationQueryControlBlock>();
        }

        wake.notify_one();
        emitQuery(control->id(), NavigationQueryEventPhase::submitted);
        return control;
    }

    void run(std::stop_token token) { // NOLINT(performance-unnecessary-value-param)
        while (!token.stop_requested()) {
            runtime_detail::ScheduledNavigationQuery scheduled;
            std::uint64_t queueWaitNanoseconds{};
            {
                std::unique_lock lock(mutex);
                wake.wait(lock, token, [this] { return stopping || !queue.empty(); });
                if (stopping || token.stop_requested())
                    return;

                scheduled = queue.pop();
                queueWaitNanoseconds = static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::steady_clock::now() - scheduled.queuedAt)
                        .count());
                metrics.recordDequeue(queueWaitNanoseconds);
            }

            auto outcome =
                runtime_detail::NavigationQueryExecutor::preflight(scheduled, queueWaitNanoseconds);
            if (!outcome) {
                scheduled.control->markRunning();
                emitQuery(scheduled.control->id(), NavigationQueryEventPhase::started);
                outcome = runtime_detail::NavigationQueryExecutor::execute(scheduled);
            }
            finish(scheduled.control, std::move(*outcome));
        }
    }

    void finish(const std::shared_ptr<runtime_detail::NavigationQueryControlBlock>& control,
                runtime_detail::NavigationQueryExecutionResult outcome) {
        const PathStatus pathStatus = outcome.path.status;
        const NavigationQueryState finalState = outcome.state;
        {
            std::lock_guard lock(mutex);
            metrics.recordCompletion(finalState, outcome.executionNanoseconds);
            queue.erase(control->id());
        }
        // A terminal handle is an externally visible completion barrier.
        // Publish aggregate bookkeeping first so waitFor() followed by stats()
        // can never observe a completed query with stale lifecycle metrics.
        control->complete(finalState, std::move(outcome.path));
        emitQuery(control->id(), NavigationQueryEventPhase::finished, pathStatus);
    }

    void cancelAll() noexcept {
        std::lock_guard lock(mutex);
        queue.requestCancellationForAll();
    }

    void stop() noexcept {
        std::vector<runtime_detail::ScheduledNavigationQuery> abandoned;
        {
            std::lock_guard lock(mutex);
            if (stopping)
                return;
            stopping = true;
            queue.requestCancellationForAll();
            abandoned = queue.drainPending();
            metrics.recordAbandoned(abandoned.size());
            for (const auto& scheduled : abandoned)
                queue.erase(scheduled.control->id());
        }

        // Publish every terminal state before calling event sinks or payload deleters.
        // Empty diagnostics keep shutdown available when allocation is already failing.
        for (const auto& scheduled : abandoned)
            scheduled.control->complete(NavigationQueryState::cancelled,
                                        {PathStatus::cancelled, {}, {}});
        for (const auto& scheduled : abandoned)
            emitQuery(scheduled.control->id(),
                      NavigationQueryEventPhase::finished,
                      PathStatus::cancelled);
        // A host release may unblock a running query; it must precede the worker join.
        abandoned.clear();

        for (auto& worker : workers)
            worker.request_stop();
        wake.notify_all();
        workers.clear();
    }

    [[nodiscard]] NavigationQuerySchedulerStats stats() const noexcept {
        std::lock_guard lock(mutex);
        return metrics.snapshot();
    }

    void recordRejection(PathStatus status) noexcept {
        {
            std::lock_guard lock(mutex);
            metrics.recordRejection();
        }
        emitQuery(0, NavigationQueryEventPhase::rejected, status);
    }

    void emitQuery(NavigationQueryId id,
                   NavigationQueryEventPhase phase,
                   std::optional<PathStatus> status = std::nullopt) const noexcept {
        if (events)
            events->emit(NavigationQueryEvent{id, phase, status});
    }

    NavigationQuerySchedulerSettings settings;
    std::shared_ptr<NavigationEventSink> events;
    mutable std::mutex mutex;
    std::condition_variable_any wake;
    runtime_detail::NavigationQueryQueue queue;
    runtime_detail::NavigationQueryMetrics metrics;
    std::vector<std::jthread> workers;
    NavigationQueryId nextId{1};
    std::uint64_t nextSequence{};
    bool stopping{};
};

NavigationQueryScheduler::NavigationQueryScheduler(NavigationQuerySchedulerSettings settings,
                                                   std::shared_ptr<NavigationEventSink> events) {
    if (settings.valid()) {
        implementation_ = std::make_unique<Implementation>(settings, std::move(events));
    }
}

NavigationQueryScheduler::~NavigationQueryScheduler() = default;
NavigationQueryScheduler::NavigationQueryScheduler(NavigationQueryScheduler&&) noexcept = default;
NavigationQueryScheduler&
NavigationQueryScheduler::operator=(NavigationQueryScheduler&&) noexcept = default;

bool NavigationQueryScheduler::valid() const noexcept {
    return implementation_ != nullptr;
}

NavigationQueryHandle NavigationQueryScheduler::submit(AsyncNavigationQuery query) {
    if (!implementation_)
        return NavigationQueryHandle(
            std::make_shared<runtime_detail::NavigationQueryControlBlock>());
    return NavigationQueryHandle(implementation_->submit(std::move(query)));
}

void NavigationQueryScheduler::cancelAll() noexcept {
    if (implementation_)
        implementation_->cancelAll();
}

void NavigationQueryScheduler::shutdown() noexcept {
    if (implementation_)
        implementation_->stop();
}

NavigationQuerySchedulerStats NavigationQueryScheduler::stats() const noexcept {
    return implementation_ ? implementation_->stats() : NavigationQuerySchedulerStats{};
}

} // namespace beyond_the_stars
