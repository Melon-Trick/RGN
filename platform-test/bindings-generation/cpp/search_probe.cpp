// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "search_probe_codec.h"
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <atomic>
#include <limits>
#include <new>
#include <type_traits>
#include <vector>

namespace {
static_assert(std::is_same_v<decltype(rgn::SearchState::value), std::uint64_t>);
constexpr rgn::SearchState goal{std::numeric_limits<std::uint64_t>::max()};
constexpr rgn::SourceRevision fixtureRevision{71, 1};

// This fixture supplies one discrete edge. The registered factory still
// constructs and advances the same native query as any other registry client.
class Space final : public rgn::SearchSpace {
public:
    rgn::SourceRevision revision() const noexcept override {
        return fixtureRevision;
    }

    rgn::SearchEvaluation evaluate(rgn::SearchState state, rgn::WorkContext&) override {
        return {rgn::SearchSourceStatus::ready, state == goal, 0};
    }

    rgn::SearchSourceStatus
    expand(rgn::SearchState state, rgn::SearchTransitionSink& output, rgn::WorkContext&) override {
        if (state.value == 0)
            output.offer({goal, {goal.value - 1}, 2, 0});
        return rgn::SearchSourceStatus::ready;
    }
};

enum class OperationRole {
    report,
    advance,
    cancel,
    copyPath
};

struct PendingOperation {
    rgn::SearchQuery& delegate;
    OperationRole role;
    std::uint64_t maximumExpansions{};
    std::span<rgn::SearchPathStep> staging;
    rgn::SearchReport snapshot;
    rgn::SearchCopyStatus copied{rgn::SearchCopyStatus::notReady};
    std::optional<rgn::SearchStatus> failure;
    bool ran{};

    PendingOperation(rgn::SearchQuery& delegate, OperationRole role)
        : delegate(delegate), role(role), snapshot(delegate.report()) {}

    bool run() noexcept {
        if (ran)
            return false;
        ran = true;
        try {
            switch (role) {
                case OperationRole::report:
                    snapshot = delegate.report();
                    break;
                case OperationRole::advance:
                    snapshot = delegate.advance(maximumExpansions);
                    break;
                case OperationRole::cancel:
                    delegate.cancel();
                    break;
                case OperationRole::copyPath:
                    copied = delegate.copyPath(staging);
                    break;
            }
            return true;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure = rgn::SearchStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure = rgn::SearchStatus::allocationFailure;
        } catch (...) {
            failure = rgn::SearchStatus::callbackFailure;
        }
        return false;
    }
};

class CallbackScope final {
public:
    explicit CallbackScope(rgn::WorkBudget& work, PendingOperation* pending = nullptr) noexcept
        : work_(work), pending_(pending), token_(nextToken()) {
        activeScope = this;
    }
    ~CallbackScope() {
        activeScope = nullptr;
    }
    CallbackScope(const CallbackScope&) = delete;
    CallbackScope& operator=(const CallbackScope&) = delete;

    [[nodiscard]] RgnSearchProbeScope token() const noexcept {
        return token_;
    }
    [[nodiscard]] static bool active() noexcept {
        return activeScope != nullptr;
    }
    [[nodiscard]] static bool available(RgnSearchProbeScope token,
                                        std::uint64_t* remaining) noexcept {
        const auto* scope = find(token);
        if (!scope || !remaining)
            return false;
        *remaining = scope->work_.limit() - scope->work_.used();
        return true;
    }
    [[nodiscard]] static PendingOperation* pending(RgnSearchProbeScope token) noexcept {
        const auto* scope = find(token);
        return scope ? scope->pending_ : nullptr;
    }

private:
    static const CallbackScope* find(RgnSearchProbeScope token) noexcept {
        return activeScope && token != 0 && activeScope->token_ == token ? activeScope : nullptr;
    }

    static RgnSearchProbeScope nextToken() noexcept {
        auto token = nextScope.load(std::memory_order_relaxed);
        const auto maximum = std::numeric_limits<RgnSearchProbeScope>::max();
        while (token != maximum) {
            if (nextScope.compare_exchange_weak(token, token + 1, std::memory_order_relaxed))
                return token;
        }
        return 0;
    }

    inline static std::atomic<RgnSearchProbeScope> nextScope{1};
    inline static thread_local CallbackScope* activeScope{};
    rgn::WorkBudget& work_;
    PendingOperation* const pending_;
    const RgnSearchProbeScope token_;
};

using HostState = std::unique_ptr<void, RgnSearchProbeRetire>;

class HostQuery final : public rgn::SearchQuery {
public:
    HostQuery(HostState state,
              std::unique_ptr<rgn::SearchQuery> delegate,
              RgnSearchProbeHost host,
              rgn::WorkBudget& work,
              std::pmr::memory_resource& memory) noexcept
        : state_(std::move(state)), delegate_(std::move(delegate)), host_(host), work_(work),
          memory_(memory) {}

    rgn::SearchReport report() const noexcept override {
        PendingOperation operation(*delegate_, OperationRole::report);
        return invoke(operation, host_.report) ? operation.snapshot : failedReport();
    }
    rgn::SearchReport advance(std::uint64_t maximumExpansions) override {
        PendingOperation operation(*delegate_, OperationRole::advance);
        operation.maximumExpansions = maximumExpansions;
        return invoke(operation, host_.advance, maximumExpansions) ? operation.snapshot
                                                                   : failedReport();
    }
    void cancel() noexcept override {
        PendingOperation operation(*delegate_, OperationRole::cancel);
        invoke(operation, host_.cancel);
    }
    rgn::SearchCopyStatus copyPath(std::span<rgn::SearchPathStep> output) noexcept override {
        return copy(output, [](const auto& step) noexcept { return step; });
    }
    rgn::SearchCopyStatus copyToWire(std::span<RgnSearchProbeStep> output) noexcept {
        return copy(output, [](const auto& step) noexcept { return search_probe::encode(step); });
    }

private:
    template <class Callback, class... Args>
    bool invoke(PendingOperation& operation, Callback callback, Args... args) const noexcept {
        if (failure_ || CallbackScope::active())
            return false;
        CallbackScope scope(work_, &operation);
        if (scope.token() != 0 && callback(state_.get(), scope.token(), args...) && operation.ran
            && !operation.failure)
            return true;
        failure_ = operation.failure.value_or(rgn::SearchStatus::callbackFailure);
        return false;
    }

    rgn::SearchReport failedReport() const noexcept {
        auto result = delegate_->report();
        result.status = failure_.value_or(rgn::SearchStatus::invalidSource);
        result.pathSize = 0;
        result.cost = 0;
        return result;
    }

    template <class Output, class Convert>
    rgn::SearchCopyStatus copy(std::span<Output> output, Convert convert) noexcept {
        using enum rgn::SearchCopyStatus;
        if (failure_ || CallbackScope::active())
            return notReady;
        PendingOperation operation(*delegate_, OperationRole::copyPath);
        if (operation.snapshot.status != rgn::SearchStatus::found)
            return notReady;
        const auto count = operation.snapshot.pathSize;
        if (output.size() < count)
            return bufferTooSmall;
        try {
            // O(K) time and K temporary native steps for the committed path.
            // One shared PMR cap covers the delegate and staging, excluding
            // host and caller storage, allocation overhead and callback work.
            std::pmr::vector<rgn::SearchPathStep> staging(count, &memory_);
            operation.staging = staging;
            if (!invoke(operation, host_.copyPath, count))
                return notReady;
            if (operation.copied != copied)
                return operation.copied;
            std::transform(staging.begin(), staging.end(), output.begin(), convert);
            return copied;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure_ = rgn::SearchStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure_ = rgn::SearchStatus::allocationFailure;
        } catch (...) {
            failure_ = rgn::SearchStatus::callbackFailure;
        }
        return notReady;
    }

    // The Rust state outlives its delegated solver and retires with this query.
    const HostState state_;
    const std::unique_ptr<rgn::SearchQuery> delegate_;
    const RgnSearchProbeHost host_;
    rgn::WorkBudget& work_;
    std::pmr::memory_resource& memory_;
    mutable std::optional<rgn::SearchStatus> failure_;
};

rgn::SearchStatus failure(rgn::SearchCreationStatus status) noexcept {
    switch (status) {
        case rgn::SearchCreationStatus::callbackFailure:
            return rgn::SearchStatus::callbackFailure;
        case rgn::SearchCreationStatus::allocationFailure:
            return rgn::SearchStatus::allocationFailure;
        default:
            return rgn::SearchStatus::invalidSource;
    }
}
}

struct RgnSearchProbe {
    Space source;
    rgn::WorkBudget work;
    rgn::QuotaResource memory;
    std::unique_ptr<rgn::SearchQuery> query;

    RgnSearchProbe(std::uint64_t credits, std::size_t bytes)
        : work(credits), memory(bytes, *std::pmr::new_delete_resource()) {}
};

RgnSearchProbeOpened
rgnSearchProbeOpen(RgnSearchProbeHost host, RgnSearchProbeLimits limits, std::uint64_t credits) {
    if (!host.retire)
        return {rgnSearchProbeInvalidSource, nullptr};
    HostState state(host.state, host.retire);
    if (!state || !host.create || !host.report || !host.advance || !host.cancel || !host.copyPath
        || CallbackScope::active())
        return {rgnSearchProbeInvalidSource, nullptr};
    try {
        auto probe = std::make_unique<RgnSearchProbe>(credits, limits.maximumBytes);
        // Charge one native credit before the synchronous host call. The
        // selected query subsequently spends from this same cumulative grant.
        if (!probe->work.consume(1))
            return {rgnSearchProbeWorkLimit, nullptr};
        rgn::SearchRegistry registry;
        auto create = [&](rgn::SearchSpace& source,
                          rgn::SearchState initial,
                          rgn::WorkBudget& work,
                          rgn::SearchLimits bounds,
                          std::pmr::memory_resource& memory) -> std::unique_ptr<rgn::SearchQuery> {
            const auto choice = [&]() {
                CallbackScope scope(work);
                if (scope.token() == 0)
                    return static_cast<RgnSearchProbeChoice>(rgnSearchProbeReject);
                return host.create(
                    state.get(), scope.token(), initial.value, search_probe::encode(bounds));
            }();
            if (choice != rgnSearchProbeUseAStar && choice != rgnSearchProbeUseDijkstra)
                throw rgn::SearchCreationStatus::callbackFailure;
            const auto key = choice == rgnSearchProbeUseAStar ? rgn::searchAlgorithms::aStar
                                                              : rgn::searchAlgorithms::dijkstra;
            auto delegated = registry.create(key, source, initial, work, bounds, memory);
            if (delegated.status == rgn::SearchCreationStatus::allocationFailure)
                throw std::bad_alloc();
            if (!delegated.query)
                return {};
            return std::make_unique<HostQuery>(
                std::move(state), std::move(delegated.query), host, work, memory);
        };
        if (!registry.add("probe.host", create))
            return {rgnSearchProbeInvalidSource, nullptr};
        auto result = registry.create("probe.host",
                                      probe->source,
                                      {0},
                                      probe->work,
                                      search_probe::decode(limits),
                                      probe->memory);
        if (!result.query)
            return {search_probe::encode(failure(result.status)), nullptr};
        const auto status = search_probe::encode(result.query->report().status);
        if (status == rgnSearchProbeCallbackFailure)
            return {status, nullptr};
        probe->query = std::move(result.query);
        return {status, probe.release()};
    } catch (const std::bad_alloc&) {
        return {rgnSearchProbeAllocationFailure, nullptr};
    } catch (...) {
        return {rgnSearchProbeCallbackFailure, nullptr};
    }
}

bool rgnSearchProbeAvailable(RgnSearchProbeScope scope, std::uint64_t* remaining) {
    return CallbackScope::available(scope, remaining);
}

bool rgnSearchProbeRun(RgnSearchProbeScope scope) {
    auto* pending = CallbackScope::pending(scope);
    return pending && pending->run();
}

bool rgnSearchProbeReadStep(RgnSearchProbeScope scope,
                            std::size_t index,
                            RgnSearchProbeStep* value) {
    const auto* pending = CallbackScope::pending(scope);
    if (!pending || pending->copied != rgn::SearchCopyStatus::copied
        || index >= pending->staging.size() || !value)
        return false;
    *value = search_probe::encode(pending->staging[index]);
    return true;
}

RgnSearchProbeReport rgnSearchProbeAdvance(RgnSearchProbe* probe, std::uint64_t maximumExpansions) {
    try {
        return search_probe::encode(probe->query->advance(maximumExpansions));
    } catch (const std::bad_alloc&) {
        return search_probe::encode(
            rgn::SearchReport{fixtureRevision, rgn::SearchStatus::allocationFailure});
    } catch (...) {
        return search_probe::encode(
            rgn::SearchReport{fixtureRevision, rgn::SearchStatus::callbackFailure});
    }
}

void rgnSearchProbeRelease(RgnSearchProbe* probe) {
    delete probe;
}

RgnSearchProbeReport rgnSearchProbeReportQuery(RgnSearchProbe* probe) {
    return search_probe::encode(probe->query->report());
}

void rgnSearchProbeCancel(RgnSearchProbe* probe) {
    probe->query->cancel();
}

RgnSearchProbeCopyStatus
rgnSearchProbeCopyPath(RgnSearchProbe* probe, RgnSearchProbeStep* output, std::size_t capacity) {
    if (!output && capacity != 0)
        return rgnSearchProbeCopyBufferTooSmall;
    // The registry entry above always publishes HostQuery. Both projections
    // use its same staged operation, with one conversion at the caller edge.
    auto& query = static_cast<HostQuery&>(*probe->query);
    return search_probe::encode(query.copyToWire({output, capacity}));
}
