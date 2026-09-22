#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/queries/navigation_path_batch.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <memory>
#include <new>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

namespace beyond_the_stars {

bool NavigationPathBatchSettings::valid() const noexcept {
    return maximumQueries > 0 && maximumResultBytes >= sizeof(PathResult) && workerCount > 0
           && workerCount <= maximumQueries;
}

struct NavigationPathBatch::Implementation {
    struct Request {
        Vec3 start, goal;
        QueryOptions options;
    };
    std::shared_ptr<const INavigationProvider> provider;
    NavigationPathBatchSettings settings;
    std::shared_ptr<std::atomic_bool> cancelled{std::make_shared<std::atomic_bool>(false)};
    std::vector<Request> requests;
    std::vector<PathResult> results;
    bool started{}, completed{};
};

NavigationPathBatch::NavigationPathBatch(std::shared_ptr<const INavigationProvider> provider,
                                         NavigationPathBatchSettings settings)
    : implementation_(std::make_unique<Implementation>()) {
    implementation_->provider = std::move(provider);
    implementation_->settings = settings;
}
NavigationPathBatch::~NavigationPathBatch() = default;

bool NavigationPathBatch::add(Vec3 start, Vec3 goal, QueryOptions options) {
    auto& state = *implementation_;
    if (state.started || !state.provider || !state.provider->valid() || !state.settings.valid()
        || state.requests.size() >= state.settings.maximumQueries
        || state.requests.size() >= state.settings.maximumResultBytes / sizeof(PathResult))
        return false;
    options.execution.addRuntimeCancellationFlag(state.cancelled);
    state.requests.push_back({start, goal, std::move(options)});
    return true;
}

bool NavigationPathBatch::execute() {
    auto& state = *implementation_;
    if (state.started || !state.provider || !state.provider->valid() || !state.settings.valid())
        return false;
    state.started = true;
    state.results.resize(state.requests.size());
    const auto revision = state.provider->queryRevision();
    const auto allowance =
        state.requests.empty() ? 0 : state.settings.maximumResultBytes / state.requests.size();
    std::atomic_size_t next{};
    auto work = [&] {
        for (;;) {
            const auto i = next.fetch_add(1, std::memory_order_relaxed);
            if (i >= state.requests.size())
                return;
            auto& request = state.requests[i];
            auto& result = state.results[i];
            if (!revision) {
                result.status = PathStatus::staleVolume;
                continue;
            }
            if (request.options.execution.cancellationRequested()) {
                result.status = PathStatus::cancelled;
                continue;
            }
            if (!request.start.finite() || !request.goal.finite() || !request.options.valid())
                continue;
            if (std::chrono::steady_clock::now() >= request.options.execution.deadline) {
                result.status = PathStatus::timedOut;
                continue;
            }
            try {
                result = state.provider->findPath(request.start, request.goal, request.options);
                if (request.options.execution.cancellationRequested()) {
                    result = {};
                    result.status = PathStatus::cancelled;
                } else if (std::chrono::steady_clock::now() >= request.options.execution.deadline) {
                    result = {};
                    result.status = PathStatus::timedOut;
                } else {
                    const auto bytes = pathDynamicStorageBytes(result.path);
                    const auto remaining = allowance - sizeof(PathResult);
                    if (bytes > remaining || result.message.capacity() > remaining - bytes) {
                        result = {};
                        result.status = PathStatus::budgetExceeded;
                    }
                }
            } catch (const std::bad_alloc&) {
                result = {};
                result.status = PathStatus::budgetExceeded;
            } catch (...) {
                result = {};
                result.status = PathStatus::invalidRequest;
            }
        }
    };
    {
        std::vector<std::jthread> workers;
        const auto count = std::min(state.settings.workerCount, state.requests.size());
        workers.reserve(count);
        // If the OS refuses more workers, the caller drains the same queue. Existing workers join.
        for (std::size_t i = 1; i < count; ++i) {
            try {
                workers.emplace_back(work);
            } catch (const std::system_error&) {
                break;
            }
        }
        work();
    }
    if (!revision || state.provider->queryRevision() != revision) {
        for (auto& result : state.results) {
            result = {};
            result.status = PathStatus::staleVolume;
        }
    }
    state.requests.clear();
    state.completed = true;
    return true;
}

void NavigationPathBatch::cancel() noexcept {
    implementation_->cancelled->store(true, std::memory_order_relaxed);
}
std::size_t NavigationPathBatch::size() const noexcept {
    return implementation_->started ? implementation_->results.size()
                                    : implementation_->requests.size();
}
const PathResult* NavigationPathBatch::result(std::size_t index) const noexcept {
    const auto& state = *implementation_;
    return state.completed && index < state.results.size() ? &state.results[index] : nullptr;
}
} // namespace beyond_the_stars
