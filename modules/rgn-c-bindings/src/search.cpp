// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "search_codec.h"
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <atomic>
#include <limits>
#include <new>
#include <thread>
#include <type_traits>
#include <vector>

namespace {
static_assert(std::is_same_v<int, std::int32_t>);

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
    explicit CallbackScope(rgn::WorkBudget& work,
                           PendingOperation* pending = nullptr,
                           rgn::SearchTransitionSink* sink = nullptr) noexcept
        : work_(&work), pending_(pending), sink_(sink), token_(nextToken()) {
        activeScope = this;
    }
    explicit CallbackScope(rgn::WorkContext& context,
                           rgn::SearchTransitionSink* sink = nullptr) noexcept
        : CallbackScope(context.work, nullptr, sink) {
        source_ = true;
    }
    ~CallbackScope() {
        activeScope = previous_;
    }
    CallbackScope(const CallbackScope&) = delete;
    CallbackScope& operator=(const CallbackScope&) = delete;

    [[nodiscard]] RgnSearchScope token() const noexcept {
        return token_;
    }
    [[nodiscard]] static bool active() noexcept {
        return activeScope != nullptr;
    }
    [[nodiscard]] static bool available(RgnSearchScope token, std::uint64_t* remaining) noexcept {
        const auto* scope = find(token);
        if (!scope || !remaining)
            return false;
        *remaining = scope->work_->limit() - scope->work_->used();
        return true;
    }
    [[nodiscard]] static bool consume(RgnSearchScope token, std::uint64_t work) noexcept {
        auto* scope = find(token);
        return scope && scope->source_ && scope->work_->consume(work);
    }
    [[nodiscard]] static PendingOperation* pending(RgnSearchScope token) noexcept {
        const auto* scope = find(token);
        return scope ? scope->pending_ : nullptr;
    }
    [[nodiscard]] static bool offer(RgnSearchScope token, RgnSearchTransition transition) noexcept {
        auto* scope = find(token);
        if (!scope || !scope->sink_ || scope->emissionClosed_)
            return false;
        try {
            if (scope->sink_->offer(rgn_c::decode(transition)))
                return true;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            scope->failure_ = rgn::SearchSourceStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            scope->failure_ = rgn::SearchSourceStatus::allocationFailure;
        } catch (...) {
            scope->failure_ = rgn::SearchSourceStatus::callbackFailure;
        }
        scope->emissionClosed_ = true;
        return false;
    }
    [[nodiscard]] rgn::SearchSourceStatus
    sourceStatus(RgnSearchSourceStatus status) const noexcept {
        return failure_.value_or(rgn_c::decode(status));
    }
    static void retire(RgnSearchRetire callback, void* state) noexcept {
        const CallbackScope guard;
        callback(state);
    }

private:
    CallbackScope() noexcept {
        activeScope = this;
    }
    static CallbackScope* find(RgnSearchScope token) noexcept {
        return activeScope && token != 0 && activeScope->token_ == token ? activeScope : nullptr;
    }
    static RgnSearchScope nextToken() noexcept {
        // One monotonically increasing identity per scope. No registry or
        // retained entry. O(1) lookup; racing owners can retry the CAS.
        auto token = nextScope.load(std::memory_order_relaxed);
        const auto maximum = std::numeric_limits<RgnSearchScope>::max();
        while (token != maximum) {
            if (nextScope.compare_exchange_weak(token, token + 1, std::memory_order_relaxed))
                return token;
        }
        return 0;
    }

    inline static std::atomic<RgnSearchScope> nextScope{1};
    inline static thread_local CallbackScope* activeScope{};
    CallbackScope* const previous_{activeScope};
    rgn::WorkBudget* const work_{};
    PendingOperation* const pending_{};
    rgn::SearchTransitionSink* const sink_{};
    const RgnSearchScope token_{};
    std::optional<rgn::SearchSourceStatus> failure_;
    bool emissionClosed_{};
    bool source_{};
};

struct RetireHost {
    RgnSearchRetire callback;
    void operator()(void* state) const noexcept {
        CallbackScope::retire(callback, state);
    }
};
using HostState = std::unique_ptr<void, RetireHost>;

class HostSpace final : public rgn::SearchSpace {
public:
    explicit HostSpace(const RgnSearchHost& host) noexcept : host_(host) {}

    rgn::SourceRevision revision() const noexcept override {
        return rgn_c::decode(host_.revision);
    }

    rgn::SearchEvaluation evaluate(rgn::SearchState state, rgn::WorkContext& context) override {
        CallbackScope scope(context);
        if (scope.token() == 0)
            return {rgn::SearchSourceStatus::callbackFailure, false, 0};
        return rgn_c::decode(host_.evaluate(host_.state, scope.token(), rgn_c::encode(state)));
    }

    rgn::SearchSourceStatus expand(rgn::SearchState state,
                                   rgn::SearchTransitionSink& sink,
                                   rgn::WorkContext& context) override {
        CallbackScope scope(context, &sink);
        if (scope.token() == 0)
            return rgn::SearchSourceStatus::callbackFailure;
        const auto status = host_.expand(host_.state, scope.token(), rgn_c::encode(state));
        return scope.sourceStatus(status);
    }

    rgn::SearchSourceStatus exhaustionStatus() const noexcept override {
        return rgn_c::decode(host_.exhaustion);
    }

private:
    const RgnSearchHost& host_;
};

rgn::SearchStatus creationFailure(rgn::SearchCreationStatus status) noexcept {
    switch (status) {
        case rgn::SearchCreationStatus::callbackFailure:
            return rgn::SearchStatus::callbackFailure;
        case rgn::SearchCreationStatus::allocationFailure:
            return rgn::SearchStatus::allocationFailure;
        default:
            return rgn::SearchStatus::invalidSource;
    }
}
} // namespace

struct RgnSearchHandle {
    // Destroy the delegate before its source, grant, and host state.
    const HostState state;
    const RgnSearchHost host;
    const std::thread::id owner{std::this_thread::get_id()};
    HostSpace source{host};
    rgn::WorkBudget work;
    rgn::QuotaResource memory;
    std::unique_ptr<rgn::SearchQuery> delegate;
    std::optional<rgn::SearchStatus> failure;

    RgnSearchHandle(HostState state, RgnSearchHost host, std::uint64_t credits, std::size_t bytes)
        : state(std::move(state)), host(host), work(credits),
          memory(bytes, *std::pmr::new_delete_resource()) {}

    [[nodiscard]] bool accessible() const noexcept {
        return !CallbackScope::active() && owner == std::this_thread::get_id();
    }

    template <class Callback, class... Args>
    bool invoke(PendingOperation& operation, Callback callback, Args... args) noexcept {
        if (failure)
            return false;
        if (callback) {
            CallbackScope scope(work, &operation);
            if (scope.token() != 0 && callback(state.get(), scope.token(), args...) && operation.ran
                && !operation.failure)
                return true;
        } else if (operation.run()) {
            // A source-only host delegates directly. O(1) dispatch and no
            // callback scope or token, excluding the native operation itself.
            return true;
        }
        failure = operation.failure.value_or(rgn::SearchStatus::callbackFailure);
        return false;
    }

    rgn::SearchReport failedReport() const noexcept {
        auto result = delegate->report();
        result.status = *failure;
        result.pathSize = 0;
        result.cost = 0;
        return result;
    }

    rgn::SearchReport report() noexcept {
        PendingOperation operation(*delegate, OperationRole::report);
        return invoke(operation, host.report) ? operation.snapshot : failedReport();
    }

    rgn::SearchReport advance(std::uint64_t maximumExpansions) noexcept {
        PendingOperation operation(*delegate, OperationRole::advance);
        operation.maximumExpansions = maximumExpansions;
        return invoke(operation, host.advance, maximumExpansions) ? operation.snapshot
                                                                  : failedReport();
    }

    void cancel() noexcept {
        PendingOperation operation(*delegate, OperationRole::cancel);
        invoke(operation, host.cancel);
    }

    rgn::SearchCopyStatus copy(std::span<RgnSearchStep> output) noexcept {
        using enum rgn::SearchCopyStatus;
        if (failure)
            return notReady;
        PendingOperation operation(*delegate, OperationRole::copyPath);
        if (operation.snapshot.status != rgn::SearchStatus::found)
            return notReady;
        const auto count = operation.snapshot.pathSize;
        if (output.size() < count)
            return bufferTooSmall;
        try {
            // O(K) time and K temporary native steps for the committed path.
            // The delegate and staging share the PMR cap. Host storage, caller
            // storage, allocation overhead and time in callbacks are separate.
            std::pmr::vector<rgn::SearchPathStep> staging(count, &memory);
            operation.staging = staging;
            if (!invoke(operation, host.copyPath, count))
                return notReady;
            if (operation.copied != copied)
                return operation.copied;
            std::transform(staging.begin(), staging.end(), output.begin(), [](const auto& step) {
                return rgn_c::encode(step);
            });
            return copied;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure = rgn::SearchStatus::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure = rgn::SearchStatus::allocationFailure;
        } catch (...) {
            failure = rgn::SearchStatus::callbackFailure;
        }
        return notReady;
    }
};

std::uint64_t rgnSearchAbiFingerprint() {
    return rgnSearchAbiFingerprintValue;
}

std::size_t rgnSearchHandleBytes() {
    return sizeof(RgnSearchHandle);
}

RgnSearchOpened rgnSearchOpen(RgnSearchHost host,
                              RgnSearchState initial,
                              RgnSearchLimits limits,
                              std::size_t maximumHandleBytes,
                              std::uint64_t credits) {
    if (!host.retire)
        return {rgnSearchInvalidSource, nullptr};
    HostState state(host.state, {host.retire});
    if (!state || !host.create || !host.evaluate || !host.expand || CallbackScope::active())
        return {rgnSearchInvalidSource, nullptr};
    if (maximumHandleBytes < sizeof(RgnSearchHandle))
        return {rgnSearchMemoryLimit, nullptr};
    if (credits == 0)
        return {rgnSearchWorkLimit, nullptr};
    try {
        auto query =
            std::make_unique<RgnSearchHandle>(std::move(state), host, credits, limits.maximumBytes);
        // Charge the factory call before invoking it. The selected delegate
        // and source callbacks spend from this same cumulative grant.
        if (!query->work.consume(1))
            return {rgnSearchWorkLimit, nullptr};
        const auto choice = [&] {
            CallbackScope scope(query->work);
            return scope.token() ? host.create(host.state, scope.token(), initial, limits)
                                 : rgnSearchReject;
        }();
        if (choice != rgnSearchUseAStar && choice != rgnSearchUseDijkstra)
            return {rgnSearchCallbackFailure, nullptr};

        const rgn::SearchRegistry registry;
        const auto strategy = choice == rgnSearchUseAStar ? rgn::searchAlgorithms::aStar
                                                          : rgn::searchAlgorithms::dijkstra;
        auto result = registry.create(strategy,
                                      query->source,
                                      rgn_c::decode(initial),
                                      query->work,
                                      rgn_c::decode(limits),
                                      query->memory);
        if (!result.query)
            return {rgn_c::encode(creationFailure(result.status)), nullptr};
        query->delegate = std::move(result.query);
        const auto status = rgn_c::encode(query->report().status);
        if (query->failure)
            return {status, nullptr};
        return {status, query.release()};
    } catch (const std::bad_alloc&) {
        return {rgnSearchAllocationFailure, nullptr};
    } catch (...) {
        return {rgnSearchCallbackFailure, nullptr};
    }
}

bool rgnSearchAvailable(RgnSearchScope scope, std::uint64_t* remaining) {
    return CallbackScope::available(scope, remaining);
}

bool rgnSearchConsume(RgnSearchScope scope, std::uint64_t work) {
    return CallbackScope::consume(scope, work);
}

bool rgnSearchOffer(RgnSearchScope scope, RgnSearchTransition transition) {
    return CallbackScope::offer(scope, transition);
}

bool rgnSearchRun(RgnSearchScope scope) {
    auto* pending = CallbackScope::pending(scope);
    return pending && pending->run();
}

bool rgnSearchReadStep(RgnSearchScope scope, std::size_t index, RgnSearchStep* value) {
    const auto* pending = CallbackScope::pending(scope);
    if (!pending || pending->copied != rgn::SearchCopyStatus::copied
        || index >= pending->staging.size() || !value)
        return false;
    *value = rgn_c::encode(pending->staging[index]);
    return true;
}

void rgnSearchRelease(RgnSearchHandle* query) {
    if (query && query->accessible())
        delete query;
}

RgnSearchReport rgnSearchAdvance(RgnSearchHandle* query, std::uint64_t maximumExpansions) {
    if (!query || !query->accessible())
        return rgn_c::encode(rgn::SearchReport{{}, rgn::SearchStatus::invalidSource});
    return rgn_c::encode(query->advance(maximumExpansions));
}

RgnSearchReport rgnSearchReportQuery(RgnSearchHandle* query) {
    if (!query || !query->accessible())
        return rgn_c::encode(rgn::SearchReport{{}, rgn::SearchStatus::invalidSource});
    return rgn_c::encode(query->report());
}

void rgnSearchCancel(RgnSearchHandle* query) {
    if (query && query->accessible())
        query->cancel();
}

RgnSearchCopyStatus
rgnSearchCopyPath(RgnSearchHandle* query, RgnSearchStep* output, std::size_t capacity) {
    if (!query || !query->accessible())
        return rgnSearchCopyNotReady;
    if ((!output && capacity != 0) || capacity > PTRDIFF_MAX / sizeof(RgnSearchStep))
        return rgnSearchCopyBufferTooSmall;
    return rgn_c::encode(query->copy({output, capacity}));
}
