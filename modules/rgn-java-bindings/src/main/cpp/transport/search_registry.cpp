// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "search_query.h"
#include "plan.h"
#include "search_delegation.h"
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::search_wire;
SearchStatus queryCode(RgnStatus code) noexcept {
    switch (code) {
        case rgnReady:
            return SearchStatus::inProgress;
        case rgnNoPath:
            return SearchStatus::noPath;
        case rgnUnsupported:
            return SearchStatus::unsupported;
        case rgnWorkLimit:
            return SearchStatus::workLimit;
        case rgnMemoryLimit:
            return SearchStatus::memoryLimit;
        case rgnStale:
            return SearchStatus::stale;
        case rgnMissingData:
            return SearchStatus::missingData;
        case rgnAllocationFailure:
            return SearchStatus::allocationFailure;
        case rgnCallbackFailure:
            return SearchStatus::callbackFailure;
        case rgnNumericRange:
            return SearchStatus::numericRange;
        case rgnCancelled:
            return SearchStatus::cancelled;
        default:
            return SearchStatus::invalidSource;
    }
}
struct Lifetime {
    uint64_t queries{}, retirementFailures{};
};
class AlgorithmQuery final : public SearchQuery {
public:
    AlgorithmQuery(RgnSearchAlgorithmDefinition definition,
                   std::shared_ptr<Lifetime> lifetime,
                   const SearchRegistry& registry,
                   RgnSearchDelegationLimits delegation,
                   SearchSpace& source,
                   SearchState initial,
                   WorkBudget& work,
                   SearchLimits limits,
                   std::pmr::memory_resource& upstream)
        : definition_(definition), lifetime_(std::move(lifetime)), source_(source),
          initial_(initial), work_(work), limits_(limits), memory_(limits.maximumBytes, upstream),
          workspace_(&memory_),
          delegates_(registry, delegation, source, initial, work, limits, memory_) {
        result_.revision = source_.revision();
        if (!result_.revision.identity || !result_.revision.revision) {
            fail(SearchStatus::invalidSource);
            return;
        }
        if (lifetime_->queries == UINT64_MAX) {
            fail(SearchStatus::numericRange);
            return;
        }
        ++lifetime_->queries;
        retained_ = true;
        const CallGuard guard;
        WorkContext context{work_, memory_};
        SourceScope scope(context, nullptr, &source_, &workspace_);
        scope.delegation = &delegates_;
        scope.maximumExpansions = delegates_.creationExpansions();
        try {
            if (!scope.token) {
                fail(SearchStatus::numericRange);
                return;
            }
            if (!work_.consume(1)) {
                fail(SearchStatus::workLimit);
                return;
            }
            const RgnSearchFactoryInput input{
                {result_.revision.identity, result_.revision.revision},
                initial.value,
                {limits.maximumStates, limits.maximumQueuedEntries, limits.maximumBytes}};
            RgnSearchReport output{};
            output.revision = input.revision;
            output.status = rgnSearchInProgress;
            const auto code =
                definition_.create(definition_.user, scope.token, &input, &state_, &output);
            scope.endCallback();
            ownsState_ = state_ || code == rgnReady;
            if (code != rgnReady)
                fail(queryCode(code));
            else
                accept(output);
        } catch (const std::bad_alloc&) {
            ownsState_ = state_ != nullptr;
            fail(SearchStatus::allocationFailure);
        } catch (...) {
            ownsState_ = state_ != nullptr;
            fail(SearchStatus::callbackFailure);
        }
        scope.endCallback();
        settle(scope);
    }
    ~AlgorithmQuery() override {
        const CallGuard guard;
        if (ownsState_) {
            try {
                definition_.destroy(state_);
            } catch (...) {
                // Destruction cannot throw through SearchQuery/FFI. Preserve the
                // violation on the still-owned registry; no callback retry.
                if (lifetime_->retirementFailures != UINT64_MAX)
                    ++lifetime_->retirementFailures;
            }
        }
        // Host destroy can still inspect its child aliases/workspace. Retire
        // children afterwards, before this owner's workspace and quota resource.
        delegates_.clear();
        if (retained_)
            --lifetime_->queries;
    }
    SearchReport report() const noexcept override {
        auto result = result_;
        result.statistics.work = work_.used();
        result.statistics.residentBytes = memory_.resident();
        result.statistics.peakBytes = memory_.peak();
        result.statistics.controlBytes = sizeof(AlgorithmQuery) + delegates_.controlBytes();
        return result;
    }
    SearchReport advance(uint64_t maximumExpansions) override {
        if (result_.status != SearchStatus::inProgress || !maximumExpansions)
            return report();
        const CallGuard guard;
        WorkContext context{work_, memory_};
        SourceScope scope(context, nullptr, &source_, &workspace_);
        scope.delegation = &delegates_;
        scope.maximumExpansions = maximumExpansions;
        try {
            if (!scope.token) {
                fail(SearchStatus::numericRange);
                return report();
            }
            if (!healthy())
                return report();
            if (!work_.consume(1)) {
                fail(SearchStatus::workLimit);
                return report();
            }
            RgnSearchReport output{};
            output.revision = {result_.revision.identity, result_.revision.revision};
            output.status = rgnSearchInProgress;
            const auto code = definition_.advance(state_, scope.token, maximumExpansions, &output);
            scope.endCallback();
            if (code != rgnReady)
                fail(queryCode(code));
            else
                accept(output);
        } catch (const std::bad_alloc&) {
            fail(SearchStatus::allocationFailure);
        } catch (...) {
            fail(SearchStatus::callbackFailure);
        }
        scope.endCallback();
        settle(scope);
        return report();
    }
    void cancel() noexcept override {
        if (result_.status != SearchStatus::inProgress)
            return;
        const CallGuard guard;
        try {
            const auto code = definition_.cancel(state_);
            fail(code == rgnReady ? SearchStatus::cancelled : queryCode(code));
        } catch (...) {
            fail(SearchStatus::callbackFailure);
        }
    }
    SearchCopyStatus copyPath(std::span<SearchPathStep> output) noexcept override {
        if (result_.status != SearchStatus::found)
            return SearchCopyStatus::notReady;
        if (output.size() < result_.pathSize)
            return SearchCopyStatus::bufferTooSmall;
        const CallGuard guard;
        WorkContext context{work_, memory_};
        SourceScope scope(context, nullptr, &source_, &workspace_);
        scope.delegation = &delegates_;
        // Copy retrieves the existing result; it cannot grow the query tree or
        // expand states behind the cached snapshot. These are operation invariants.
        scope.mayDelegateCreate = false;
        scope.maximumExpansions = 0;
        try {
            if (!scope.token) {
                fail(SearchStatus::numericRange);
                return copyFailure();
            }
            if (!healthy())
                return copyFailure();
            if (!work_.consume(result_.pathSize)) {
                fail(SearchStatus::workLimit);
                return SearchCopyStatus::workLimit;
            }
            // P path steps: O(P) bounded staging and validation, no caller writes
            // until success. Goal evaluation/host copy and allocator costs are
            // separate; staging shares the explicit query workspace byte cap.
            std::pmr::vector<RgnSearchPathStep> path(&memory_);
            path.resize(result_.pathSize);
            const auto code = definition_.copy(state_, scope.token, path.data(), path.size());
            scope.endCallback();
            if (code != rgnReady)
                fail(queryCode(code));
            else {
                for (std::size_t i = 0; i < path.size(); ++i) {
                    const auto& step = path[i];
                    if (step.reserved || step.hasAction > 1 || !std::isfinite(step.cost)
                        || step.cost < 0
                        || (!i
                            && (step.state != initial_.value || step.hasAction || step.cost != 0))
                        || (i && (!step.hasAction || step.cost < path[i - 1].cost))) {
                        fail(SearchStatus::invalidSource);
                        break;
                    }
                }
                if (path.back().cost != result_.cost)
                    fail(SearchStatus::invalidSource);
                if (result_.status == SearchStatus::found) {
                    SourceScope validation(context, nullptr, &source_, &workspace_);
                    RgnSearchEvaluation terminal{};
                    const auto status =
                        rgnSearchSourceEvaluate(validation.token, path.back().state, &terminal);
                    validation.endCallback();
                    if (status != rgnReady || !terminal.goal)
                        fail(SearchStatus::invalidSource);
                    settle(validation);
                }
            }
            scope.endCallback();
            settle(scope);
            if (!healthy() || result_.status != SearchStatus::found)
                return copyFailure();
            for (std::size_t i = 0; i < path.size(); ++i) {
                const auto& step = path[i];
                output[i] = {{step.state},
                             step.hasAction ? std::optional<SearchAction>{{step.action}}
                                            : std::nullopt,
                             step.cost};
            }
            return SearchCopyStatus::copied;
        } catch (const std::bad_alloc&) {
            fail(memory_.exhausted() ? SearchStatus::memoryLimit : SearchStatus::allocationFailure);
        } catch (...) {
            fail(SearchStatus::callbackFailure);
        }
        scope.endCallback();
        settle(scope);
        return copyFailure();
    }

private:
    void accept(const RgnSearchReport& output) noexcept {
        if (output.statistics.states < delegates_.states()
            || output.statistics.queued < delegates_.queued()
            || output.status > rgnSearchNumericRange || output.reserved
            || !std::isfinite(output.cost) || output.cost < 0
            || output.revision.identity != result_.revision.identity
            || output.revision.revision != result_.revision.revision
            || output.statistics.staleEntries < result_.statistics.staleEntries
            || output.statistics.staleEntries > work_.used()
            || output.statistics.states > limits_.maximumStates
            || output.statistics.queued > limits_.maximumQueuedEntries
            || (output.status == rgnSearchFound
                && (!output.pathSize || output.pathSize > limits_.maximumStates))
            || (output.status != rgnSearchFound && output.pathSize))
            fail(SearchStatus::invalidSource);
        else {
            result_.status = static_cast<SearchStatus>(output.status);
            result_.pathSize = output.pathSize;
            result_.cost = output.cost;
            result_.statistics.states = output.statistics.states;
            result_.statistics.queued = output.statistics.queued;
            result_.statistics.staleEntries = output.statistics.staleEntries;
        }
    }
    void fail(SearchStatus status) noexcept {
        result_.status = status;
        result_.pathSize = 0;
    }
    bool healthy() noexcept {
        if (source_.revision() != result_.revision)
            fail(SearchStatus::stale);
        else if (work_.exhausted())
            fail(SearchStatus::workLimit);
        else if (memory_.allocationFailed())
            fail(SearchStatus::allocationFailure);
        else if (memory_.exhausted())
            fail(SearchStatus::memoryLimit);
        return result_.status == SearchStatus::inProgress || result_.status == SearchStatus::found;
    }
    void settle(const SourceScope& scope) noexcept {
        result_.statistics.sourceCalls += scope.sourceCalls;
        result_.statistics.expansions += scope.expansions;
        result_.statistics.generated += scope.generated;
        if (scope.failure == SearchSourceStatus::stateLimit)
            fail(SearchStatus::stateLimit);
        else if (scope.failure != SearchSourceStatus::ready)
            fail(queryCode(wire(scope.failure)));
        (void)healthy();
        if (result_.status == SearchStatus::noPath) {
            const auto status = source_.exhaustionStatus();
            if (status != SearchSourceStatus::ready)
                fail(queryCode(wire(status)));
        }
    }
    SearchCopyStatus copyFailure() const noexcept {
        return result_.status == SearchStatus::workLimit ? SearchCopyStatus::workLimit
               : result_.status == SearchStatus::stale   ? SearchCopyStatus::stale
                                                         : SearchCopyStatus::notReady;
    }
    RgnSearchAlgorithmDefinition definition_;
    std::shared_ptr<Lifetime> lifetime_;
    SearchSpace& source_;
    SearchState initial_;
    WorkBudget& work_;
    SearchLimits limits_;
    QuotaResource memory_;
    std::pmr::monotonic_buffer_resource workspace_;
    SearchDelegation delegates_;
    SearchReport result_;
    void* state_{};
    bool ownsState_{}, retained_{};
};
struct RegistryState {
    explicit RegistryState(RgnSearchRegistryInput input, RgnSearchDelegationLimits delegated)
        : limits(input), delegation(delegated), work(input.work),
          lifetime(std::make_shared<Lifetime>()) {}
    RgnSearchRegistryInput limits;
    RgnSearchDelegationLimits delegation;
    WorkBudget work;
    std::shared_ptr<Lifetime> lifetime;
    SearchRegistry registry;
    uint64_t strategies{}, keyBytes{};
};
}
struct RgnSearchRegistry {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<RegistryState> state;
};
namespace {
RgnStatus accessRegistry(const RgnSearchRegistry* registry) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!registry)
        return rgnInvalid;
    return registry->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
void registryReport(const RgnSearchRegistry& handle, RgnSearchRegistryReport& output) noexcept {
    const auto& state = *handle.state;
    output = {state.strategies,
              state.keyBytes,
              state.work.used(),
              sizeof(RgnSearchRegistry) + sizeof(RegistryState) + sizeof(Lifetime),
              state.lifetime->retirementFailures};
}
}
RgnStatus
rgn_java::search_wire::shareRegistry(const RgnSearchRegistry* handle,
                                     std::shared_ptr<const SearchRegistry>& output) noexcept {
    if (const auto status = accessRegistry(handle); status != rgnReady)
        return status;
    output = {handle->state, &handle->state->registry};
    return rgnReady;
}
extern "C" RgnStatus rgnSearchRegistryCreate(const RgnSearchRegistryInput* input,
                                             RgnSearchRegistry** handle,
                                             RgnSearchRegistryReport* output) {
    const RgnSearchDelegationLimits disabled{};
    return rgnSearchRegistryCreateWithDelegation(input, &disabled, handle, output);
}
extern "C" RgnStatus
rgnSearchRegistryCreateWithDelegation(const RgnSearchRegistryInput* input,
                                      const RgnSearchDelegationLimits* delegation,
                                      RgnSearchRegistry** handle,
                                      RgnSearchRegistryReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !delegation)
        return rgnInvalid;
    const CallGuard guard;
    try {
        auto value = std::make_unique<RgnSearchRegistry>();
        value->state = std::make_shared<RegistryState>(*input, *delegation);
        if (!value->state->work.consume(1))
            return rgnWorkLimit;
        registryReport(*value, *output);
        *handle = value.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnSearchRegistryAdd(RgnSearchRegistry* handle,
                                          RgnSearchKey key,
                                          const RgnSearchAlgorithmDefinition* definition,
                                          RgnSearchRegistryReport* output) {
    if (const auto status = accessRegistry(handle); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    registryReport(*handle, *output);
    if (!definition || !definition->create || !definition->advance || !definition->copy
        || !definition->cancel || !definition->destroy || !key.data || !key.bytes
        || key.bytes > PTRDIFF_MAX)
        return rgnInvalid;
    const CallGuard guard;
    auto& state = *handle->state;
    if (state.strategies >= state.limits.maximumStrategies
        || key.bytes > state.limits.maximumKeyBytes - state.keyBytes)
        return rgnMemoryLimit;
    if (!state.work.consume(1) || !state.work.consume(key.bytes)) {
        registryReport(*handle, *output);
        return rgnWorkLimit;
    }
    try {
        const auto owned = *definition;
        const auto lifetime = state.lifetime;
        const auto delegation = state.delegation;
        const auto* registry = &state.registry;
        // N custom factories/B key bytes: O(N+B) retained standard storage.
        // K-byte add/hash lookup: average O(K), worst O(N*K). Key/setup work
        // is charged; allocator/host captures and integrated entries are separate.
        const bool added = state.registry.add(
            std::string(key.data, key.bytes),
            [owned, lifetime, delegation, registry](
                auto& source, auto initial, auto& work, auto limits, auto& memory) {
                return std::make_unique<AlgorithmQuery>(
                    owned, lifetime, *registry, delegation, source, initial, work, limits, memory);
            });
        if (added) {
            ++state.strategies;
            state.keyBytes += key.bytes;
        }
        registryReport(*handle, *output);
        return added ? rgnReady : rgnInvalid;
    } catch (const std::bad_alloc&) {
        registryReport(*handle, *output);
        return rgnAllocationFailure;
    } catch (...) {
        registryReport(*handle, *output);
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnSearchRegistryInspect(const RgnSearchRegistry* handle,
                                              RgnSearchRegistryReport* output) {
    if (const auto status = accessRegistry(handle); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    registryReport(*handle, *output);
    return rgnReady;
}
extern "C" RgnStatus rgnSearchRegistryDestroy(RgnSearchRegistry* handle) {
    if (const auto status = accessRegistry(handle); status != rgnReady)
        return status;
    if (handle->state.use_count() != 1 || handle->state->lifetime->queries)
        return rgnAuthorityUnresolved;
    const CallGuard guard;
    delete handle;
    return rgnReady;
}

namespace {
SourceScope* algorithmScope(uint64_t token) noexcept {
    auto* scope = sourceScope(token);
    if (!scope)
        return nullptr;
    if (!scope->source || scope->sourceBusy) {
        scope->failure = SearchSourceStatus::invalid;
        return nullptr;
    }
    return scope;
}
class Consumer final : public SearchTransitionSink {
public:
    Consumer(SourceScope& scope, RgnSearchTransitionConsumer callback, void* user)
        : scope_(scope), callback_(callback), user_(user) {}
    bool offer(const SearchTransition& input) override {
        if (stopped_ || !std::isfinite(input.cost) || input.cost < 0) {
            scope_.failure = SearchSourceStatus::invalid;
            return false;
        }
        if (!scope_.context.work.consume(1))
            return false;
        ++scope_.generated;
        SourceScope borrow(scope_.context, nullptr, nullptr, scope_.workspace);
        RgnSearchTransition value{
            input.target.value, input.action.value, input.cost, input.priority, 0};
        const auto status = callbackCode(callback_(user_, borrow.token, &value));
        const auto result = borrow.status(status);
        if (result != SearchSourceStatus::ready) {
            stopped_ = true;
            scope_.failure = result;
            return false;
        }
        return true;
    }

private:
    SourceScope& scope_;
    RgnSearchTransitionConsumer callback_;
    void* user_;
    bool stopped_{};
};
}
extern "C" RgnStatus
rgnSearchSourceEvaluate(uint64_t token, uint64_t state, RgnSearchEvaluation* output) {
    auto* scope = algorithmScope(token);
    if (!scope)
        return sourceScope(token) ? rgnInvalid : rgnStale;
    if (!output) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    *output = {rgnSearchSourceInvalid, 0, 0};
    if (!scope->context.work.consume(1))
        return rgnWorkLimit;
    ++scope->sourceCalls;
    scope->sourceBusy = true;
    try {
        auto value = scope->source->evaluate({state}, scope->context);
        if (value.status == SearchSourceStatus::ready
            && (!std::isfinite(value.heuristic) || value.heuristic < 0
                || (value.goal && value.heuristic != 0)))
            value.status = SearchSourceStatus::invalid;
        *output = {static_cast<uint32_t>(value.status), value.goal ? 1U : 0U, value.heuristic};
        if (value.status != SearchSourceStatus::ready)
            scope->failure = value.status;
    } catch (const std::bad_alloc&) {
        scope->failure = SearchSourceStatus::allocationFailure;
    } catch (...) {
        scope->failure = SearchSourceStatus::callbackFailure;
    }
    scope->sourceBusy = false;
    return wire(scope->status(scope->failure));
}
extern "C" RgnStatus rgnSearchSourceExpand(uint64_t token,
                                           uint64_t state,
                                           RgnSearchTransitionConsumer callback,
                                           void* user,
                                           uint32_t* output) {
    auto* scope = algorithmScope(token);
    if (!scope)
        return sourceScope(token) ? rgnInvalid : rgnStale;
    if (!output || !callback || scope->expansions >= scope->maximumExpansions) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    *output = rgnSearchSourceInvalid;
    if (!scope->context.work.consume(1))
        return rgnWorkLimit;
    ++scope->sourceCalls;
    ++scope->expansions;
    scope->sourceBusy = true;
    try {
        Consumer sink(*scope, callback, user);
        const auto status = scope->source->expand({state}, sink, scope->context);
        if (status != SearchSourceStatus::ready)
            scope->failure = status;
    } catch (const std::bad_alloc&) {
        scope->failure = SearchSourceStatus::allocationFailure;
    } catch (...) {
        scope->failure = SearchSourceStatus::callbackFailure;
    }
    scope->sourceBusy = false;
    const auto status = scope->status(scope->failure);
    *output = static_cast<uint32_t>(status);
    return wire(status);
}
extern "C" RgnStatus rgnSearchSourceExhaustion(uint64_t token, uint32_t* output) {
    auto* scope = algorithmScope(token);
    if (!scope)
        return sourceScope(token) ? rgnInvalid : rgnStale;
    if (!output) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    scope->sourceBusy = true;
    const auto status = scope->source->exhaustionStatus();
    scope->sourceBusy = false;
    if (status != SearchSourceStatus::ready)
        scope->failure = status;
    const auto settled = scope->status(scope->failure);
    *output = static_cast<uint32_t>(settled);
    return wire(settled);
}
extern "C" RgnStatus
rgnSearchWorkspaceAllocate(uint64_t token, uint64_t bytes, uint64_t alignment, void** output) {
    auto* scope = sourceScope(token);
    if (!scope)
        return rgnStale;
    if (!scope->workspace) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    // Same validity rules as scratch; this resource belongs to the algorithm
    // query. Its blocks remain live until destruction, never until token reuse.
    if (!output || !bytes || !alignment || (alignment & (alignment - 1)) || bytes > SIZE_MAX
        || alignment > SIZE_MAX) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    *output = nullptr;
    try {
        *output = scope->workspace->allocate(bytes, alignment);
        return rgnReady;
    } catch (const std::bad_alloc&) {
        scope->failure = SearchSourceStatus::memoryLimit;
        return rgnMemoryLimit;
    } catch (...) {
        scope->failure = SearchSourceStatus::callbackFailure;
        return rgnCallbackFailure;
    }
}
