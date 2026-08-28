#include <BeyondTheStars/Navigation/Runtime/NavigationQueryScheduler.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace detail {

struct AsyncNavigationQueryState {
    NavigationQueryId id{};
    std::atomic<NavigationQueryState> state{NavigationQueryState::rejected};
    std::shared_ptr<std::atomic_bool> cancelled =
        std::make_shared<std::atomic_bool>(false);
    mutable std::mutex mutex;
    std::condition_variable completed;
    std::optional<PathResult> result;
};

} // namespace detail
namespace {

bool terminal(NavigationQueryState state) noexcept {
    return state == NavigationQueryState::rejected ||
           state == NavigationQueryState::succeeded ||
           state == NavigationQueryState::failed ||
           state == NavigationQueryState::cancelled ||
           state == NavigationQueryState::timedOut;
}

} // namespace

NavigationQueryHandle::NavigationQueryHandle(
    std::shared_ptr<detail::AsyncNavigationQueryState> state)
    : state_(std::move(state)) {}

NavigationQueryId NavigationQueryHandle::id() const noexcept {
    return state_ ? state_->id : 0;
}
bool NavigationQueryHandle::valid() const noexcept {
    return state_ && state_->state.load() != NavigationQueryState::rejected;
}
NavigationQueryState NavigationQueryHandle::state() const noexcept {
    return state_ ? state_->state.load() : NavigationQueryState::rejected;
}
bool NavigationQueryHandle::ready() const noexcept { return terminal(state()); }
bool NavigationQueryHandle::cancel() const noexcept {
    if (!state_ || terminal(state_->state.load())) return false;
    state_->cancelled->store(true);
    return true;
}
bool NavigationQueryHandle::waitFor(std::chrono::milliseconds timeout) const {
    if (!state_ || timeout.count() < 0) return false;
    std::unique_lock lock(state_->mutex);
    return state_->completed.wait_for(lock, timeout, [&] {
        return terminal(state_->state.load());
    });
}
std::optional<PathResult> NavigationQueryHandle::result() const {
    if (!state_ || !ready()) return std::nullopt;
    std::lock_guard lock(state_->mutex);
    return state_->result;
}

struct NavigationQueryScheduler::Implementation {
    struct Work {
        int priority{};
        std::uint64_t sequence{};
        AsyncNavigationQuery query;
        std::shared_ptr<detail::AsyncNavigationQueryState> state;
        std::chrono::steady_clock::time_point queuedAt{};
    };
    struct WorkOrder {
        bool operator()(const Work& lhs, const Work& rhs) const noexcept {
            if (lhs.priority != rhs.priority) return lhs.priority < rhs.priority;
            return lhs.sequence > rhs.sequence;
        }
    };

    Implementation(
        NavigationQuerySchedulerSettings selected,
        std::shared_ptr<NavigationEventSink> selectedEvents)
        : settings(selected), events(std::move(selectedEvents)) {
        workers.reserve(settings.workerCount);
        for (std::size_t index = 0; index < settings.workerCount; ++index)
            workers.emplace_back([this](std::stop_token token) { run(token); });
    }

    ~Implementation() { stop(); }

    void run(std::stop_token token) {
        while (!token.stop_requested()) {
            Work work;
            std::uint64_t queueWaitNanoseconds{};
            {
                std::unique_lock lock(mutex);
                wake.wait(lock, token, [&] { return stopping || !pending.empty(); });
                if (stopping || token.stop_requested()) return;
                work = pending.top();
                pending.pop();
                --queued;
                ++running;
                queueWaitNanoseconds = static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::steady_clock::now() - work.queuedAt).count());
                totalQueueWaitNanoseconds += queueWaitNanoseconds;
            }

            if (work.state->cancelled->load()) {
                finish(work.state, NavigationQueryState::cancelled,
                       {PathStatus::cancelled, {}, "query cancelled before execution"}, 0);
                continue;
            }
            if (work.query.maximumQueueWait.count() > 0 &&
                queueWaitNanoseconds >= static_cast<std::uint64_t>(
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        work.query.maximumQueueWait).count())) {
                finish(work.state, NavigationQueryState::timedOut,
                       {PathStatus::timedOut, {},
                        "query exceeded its queue-wait budget"}, 0);
                continue;
            }
            work.state->state.store(NavigationQueryState::running);
            emitQuery(work.state->id, NavigationQueryEventPhase::started);
            QueryOptions options = work.query.options;
            options.execution.cancellationFlag = work.state->cancelled;
            if (work.query.maximumRuntime.count() > 0)
                options.execution.deadline = std::chrono::steady_clock::now() +
                                   work.query.maximumRuntime;
            const auto executionStarted = std::chrono::steady_clock::now();
            PathResult result = work.query.snapshot->findPath(
                work.query.start, work.query.goal, options,
                work.query.maximumInterVolumeGap);
            const auto executionNanoseconds = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::steady_clock::now() - executionStarted).count());
            NavigationQueryState state = NavigationQueryState::failed;
            if (result.status == PathStatus::cancelled) state = NavigationQueryState::cancelled;
            else if (result.status == PathStatus::timedOut) state = NavigationQueryState::timedOut;
            else if (result) state = NavigationQueryState::succeeded;
            finish(work.state, state, std::move(result), executionNanoseconds);
        }
    }

    void finish(const std::shared_ptr<detail::AsyncNavigationQueryState>& state,
                NavigationQueryState finalState, PathResult result,
                std::uint64_t executionNanoseconds) {
        const PathStatus pathStatus = result.status;
        {
            std::lock_guard stateLock(state->mutex);
            state->result = std::move(result);
            state->state.store(finalState);
        }
        state->completed.notify_all();
        {
            std::lock_guard lock(mutex);
            --running;
            ++completed;
            if (finalState == NavigationQueryState::cancelled) ++cancelled;
            if (finalState == NavigationQueryState::timedOut) ++timedOut;
            totalExecutionNanoseconds += executionNanoseconds;
            active.erase(state->id);
        }
        emitQuery(
            state->id, NavigationQueryEventPhase::finished, pathStatus);
    }

    void emitQuery(
        NavigationQueryId id, NavigationQueryEventPhase phase,
        std::optional<PathStatus> status = std::nullopt) noexcept {
        if (events)
            events->emit(NavigationQueryEvent{id, phase, status});
    }

    void stop() noexcept {
        std::vector<std::shared_ptr<detail::AsyncNavigationQueryState>> abandoned;
        {
            std::lock_guard lock(mutex);
            if (stopping) return;
            stopping = true;
            for (const auto& [id, state] : active) {
                static_cast<void>(id);
                state->cancelled->store(true);
            }
            while (!pending.empty()) {
                abandoned.push_back(pending.top().state);
                pending.pop();
            }
            queued = 0;
        }
        for (const auto& state : abandoned) {
            state->cancelled->store(true);
            {
                std::lock_guard stateLock(state->mutex);
                state->result = PathResult{
                    PathStatus::cancelled, {}, "scheduler shut down"};
                state->state.store(NavigationQueryState::cancelled);
            }
            state->completed.notify_all();
            emitQuery(
                state->id, NavigationQueryEventPhase::finished,
                PathStatus::cancelled);
        }
        {
            std::lock_guard lock(mutex);
            completed += abandoned.size();
            cancelled += abandoned.size();
            for (const auto& state : abandoned) active.erase(state->id);
        }
        for (auto& worker : workers) worker.request_stop();
        wake.notify_all();
        workers.clear();
    }

    NavigationQuerySchedulerSettings settings;
    std::shared_ptr<NavigationEventSink> events;
    mutable std::mutex mutex;
    std::condition_variable_any wake;
    std::priority_queue<Work, std::vector<Work>, WorkOrder> pending;
    std::unordered_map<NavigationQueryId,
                       std::shared_ptr<detail::AsyncNavigationQueryState>> active;
    std::vector<std::jthread> workers;
    NavigationQueryId nextId{1};
    std::uint64_t nextSequence{};
    std::size_t queued{};
    std::size_t running{};
    std::uint64_t submitted{};
    std::uint64_t completed{};
    std::uint64_t cancelled{};
    std::uint64_t timedOut{};
    std::uint64_t rejected{};
    std::size_t queueHighWatermark{};
    std::uint64_t totalQueueWaitNanoseconds{};
    std::uint64_t totalExecutionNanoseconds{};
    bool stopping{};
};

NavigationQueryScheduler::NavigationQueryScheduler(
    NavigationQuerySchedulerSettings settings,
    std::shared_ptr<NavigationEventSink> events) {
    if (settings.valid())
        implementation_ = std::make_unique<Implementation>(
            settings, std::move(events));
}
NavigationQueryScheduler::~NavigationQueryScheduler() = default;
NavigationQueryScheduler::NavigationQueryScheduler(NavigationQueryScheduler&&) noexcept = default;
NavigationQueryScheduler& NavigationQueryScheduler::operator=(NavigationQueryScheduler&&) noexcept = default;
bool NavigationQueryScheduler::valid() const noexcept { return implementation_ != nullptr; }

NavigationQueryHandle NavigationQueryScheduler::submit(AsyncNavigationQuery query) {
    auto state = std::make_shared<detail::AsyncNavigationQueryState>();
    if (!implementation_ || !query.snapshot || !query.start.finite() ||
        !query.goal.finite() || query.maximumQueueWait.count() < 0 ||
        query.maximumRuntime.count() < 0) {
        if (implementation_)
            implementation_->emitQuery(
                0, NavigationQueryEventPhase::rejected,
                PathStatus::invalidRequest);
        return NavigationQueryHandle(std::move(state));
    }
    bool rejectedByBudget{};
    {
        std::lock_guard lock(implementation_->mutex);
        if (implementation_->stopping ||
            implementation_->queued >=
                implementation_->settings.maximumQueuedQueries) {
            ++implementation_->rejected;
            rejectedByBudget = true;
        } else {
            state->id = implementation_->nextId++;
            state->state.store(NavigationQueryState::queued);
            implementation_->pending.push(
                {query.priority, implementation_->nextSequence++,
                 std::move(query), state, std::chrono::steady_clock::now()});
            implementation_->active.emplace(state->id, state);
            ++implementation_->queued;
            implementation_->queueHighWatermark = std::max(
                implementation_->queueHighWatermark, implementation_->queued);
            ++implementation_->submitted;
            implementation_->wake.notify_one();
        }
    }
    if (rejectedByBudget) {
        implementation_->emitQuery(
            0, NavigationQueryEventPhase::rejected,
            PathStatus::budgetExceeded);
        return NavigationQueryHandle(std::move(state));
    }
    implementation_->emitQuery(
        state->id, NavigationQueryEventPhase::submitted);
    return NavigationQueryHandle(std::move(state));
}

void NavigationQueryScheduler::cancelAll() noexcept {
    if (!implementation_) return;
    std::lock_guard lock(implementation_->mutex);
    for (const auto& [id, state] : implementation_->active) {
        static_cast<void>(id);
        state->cancelled->store(true);
    }
}
void NavigationQueryScheduler::shutdown() noexcept {
    if (implementation_) implementation_->stop();
}
NavigationQuerySchedulerStats NavigationQueryScheduler::stats() const noexcept {
    if (!implementation_) return {};
    std::lock_guard lock(implementation_->mutex);
    return {implementation_->queued, implementation_->running,
            implementation_->submitted, implementation_->completed,
            implementation_->cancelled, implementation_->timedOut,
            implementation_->rejected,
            implementation_->queueHighWatermark,
            implementation_->totalQueueWaitNanoseconds,
            implementation_->totalExecutionNanoseconds};
}

} // namespace beyond_the_stars
