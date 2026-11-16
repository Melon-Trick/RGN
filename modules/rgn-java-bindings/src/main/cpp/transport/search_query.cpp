// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "search_query.h"
#include "borrow_token.h"
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <bit>
#include <limits>
#include <memory_resource>
#include <string>
#include <vector>

namespace rgn_java::search_wire {
using namespace rgn;
using namespace rgn_java;
static_assert(static_cast<uint32_t>(SearchStatus::inProgress) == rgnSearchInProgress);
static_assert(static_cast<uint32_t>(SearchStatus::found) == rgnSearchFound);
static_assert(static_cast<uint32_t>(SearchStatus::noPath) == rgnSearchNoPath);
static_assert(static_cast<uint32_t>(SearchStatus::workLimit) == rgnSearchWorkLimit);
static_assert(static_cast<uint32_t>(SearchStatus::memoryLimit) == rgnSearchMemoryLimit);
static_assert(static_cast<uint32_t>(SearchStatus::stateLimit) == rgnSearchStateLimit);
static_assert(static_cast<uint32_t>(SearchStatus::frontierLimit) == rgnSearchFrontierLimit);
static_assert(static_cast<uint32_t>(SearchStatus::missingData) == rgnSearchMissingData);
static_assert(static_cast<uint32_t>(SearchStatus::stale) == rgnSearchStale);
static_assert(static_cast<uint32_t>(SearchStatus::unsupported) == rgnSearchUnsupported);
static_assert(static_cast<uint32_t>(SearchStatus::invalidSource) == rgnSearchInvalidSource);
static_assert(static_cast<uint32_t>(SearchStatus::cancelled) == rgnSearchCancelled);
static_assert(static_cast<uint32_t>(SearchStatus::allocationFailure) == rgnSearchAllocationFailure);
static_assert(static_cast<uint32_t>(SearchStatus::callbackFailure) == rgnSearchCallbackFailure);
static_assert(static_cast<uint32_t>(SearchStatus::numericRange) == rgnSearchNumericRange);
static_assert(static_cast<uint32_t>(SearchSourceStatus::ready) == rgnSearchSourceReady);
static_assert(static_cast<uint32_t>(SearchSourceStatus::missingData) == rgnSearchSourceMissingData);
static_assert(static_cast<uint32_t>(SearchSourceStatus::unsupported) == rgnSearchSourceUnsupported);
static_assert(static_cast<uint32_t>(SearchSourceStatus::invalid) == rgnSearchSourceInvalid);
static_assert(static_cast<uint32_t>(SearchSourceStatus::workLimit) == rgnSearchSourceWorkLimit);
static_assert(static_cast<uint32_t>(SearchSourceStatus::memoryLimit) == rgnSearchSourceMemoryLimit);
static_assert(static_cast<uint32_t>(SearchSourceStatus::stateLimit) == rgnSearchSourceStateLimit);
static_assert(static_cast<uint32_t>(SearchSourceStatus::stale) == rgnSearchSourceStale);
static_assert(static_cast<uint32_t>(SearchSourceStatus::allocationFailure)
              == rgnSearchSourceAllocationFailure);
static_assert(static_cast<uint32_t>(SearchSourceStatus::callbackFailure)
              == rgnSearchSourceCallbackFailure);
static_assert(static_cast<uint32_t>(SearchSourceStatus::numericRange)
              == rgnSearchSourceNumericRange);
RgnSearchStatistics statistics(const SearchStatistics& value) noexcept {
    return {value.work,
            value.sourceCalls,
            value.expansions,
            value.generated,
            value.staleEntries,
            value.states,
            value.queued,
            value.residentBytes,
            value.peakBytes,
            value.controlBytes};
}
void writeReport(const SearchReport& value, RgnSearchReport& output) noexcept {
    output = {{value.revision.identity, value.revision.revision},
              static_cast<uint32_t>(value.status),
              0,
              value.pathSize,
              value.cost,
              statistics(value.statistics),
              0,
              0};
}
RgnStatus queryStatus(SearchStatus code) noexcept {
    if (code == SearchStatus::inProgress)
        return rgnPlanning;
    if (code == SearchStatus::found)
        return rgnReady;
    if (code == SearchStatus::cancelled)
        return rgnCancelled;
    return wire(code);
}
SearchSourceStatus sourceCode(uint32_t code) noexcept {
    return code <= rgnSearchSourceNumericRange ? static_cast<SearchSourceStatus>(code)
                                               : SearchSourceStatus::invalid;
}
SearchSourceStatus callbackCode(RgnStatus code) noexcept {
    switch (code) {
        case rgnReady:
            return SearchSourceStatus::ready;
        case rgnMissingData:
            return SearchSourceStatus::missingData;
        case rgnUnsupported:
            return SearchSourceStatus::unsupported;
        case rgnWorkLimit:
            return SearchSourceStatus::workLimit;
        case rgnMemoryLimit:
            return SearchSourceStatus::memoryLimit;
        case rgnStale:
            return SearchSourceStatus::stale;
        case rgnAllocationFailure:
            return SearchSourceStatus::allocationFailure;
        case rgnCallbackFailure:
            return SearchSourceStatus::callbackFailure;
        case rgnNumericRange:
            return SearchSourceStatus::numericRange;
        default:
            return SearchSourceStatus::invalid;
    }
}
thread_local SourceScope* activeSource{};
SourceScope::SourceScope(WorkContext& value,
                         SearchTransitionSink* output,
                         SearchSpace* input,
                         std::pmr::memory_resource* retained)
    : context(value), sink(output), token(borrowToken()), previous(activeSource), source(input),
      workspace(retained), scratch(&value.memory) {
    activeSource = this;
    if (!token)
        failure = SearchSourceStatus::numericRange;
}
SourceScope::~SourceScope() {
    activeSource = previous;
}
void SourceScope::endCallback() noexcept {
    callbackActive = false;
    scratch.release();
}
SearchSourceStatus SourceScope::status(SearchSourceStatus result) const noexcept {
    if (context.work.exhausted())
        return SearchSourceStatus::workLimit;
    return failure == SearchSourceStatus::ready ? result : failure;
}
SourceScope* sourceScope(uint64_t token) noexcept {
    return token && activeSource && activeSource->token == token && activeSource->callbackActive
               ? activeSource
               : nullptr;
}
SourceSuspension::SourceSuspension() noexcept : previous_(activeSource) {
    // O(1) stack/TLS and no allocation. A physical host must not inherit
    // a parent's search capability. The host's own work is charged separately.
    activeSource = nullptr;
}
SourceSuspension::~SourceSuspension() {
    activeSource = previous_;
}
}
namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::search_wire;
class Source final : public SearchSpace {
public:
    explicit Source(RgnSearchSpace callbacks) : callbacks_(callbacks) {}
    SourceRevision revision() const noexcept override {
        try {
            const auto result = callbacks_.revision(callbacks_.user);
            if (!result.identity || !result.revision)
                metadataFailure_ = SearchStatus::invalidSource;
            return rgn_java::revision(result);
        } catch (...) {
            metadataFailure_ = SearchStatus::callbackFailure;
            return {};
        }
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        try {
            return sourceCode(callbacks_.exhaustion(callbacks_.user));
        } catch (...) {
            return SearchSourceStatus::callbackFailure;
        }
    }
    SearchEvaluation evaluate(SearchState state, WorkContext& context) override {
        SourceScope scope(context);
        if (!scope.token)
            return {scope.failure, false, 0};
        RgnSearchEvaluation output{rgnSearchSourceInvalid, 0, 0};
        try {
            auto result = callbackCode(
                callbacks_.evaluate(callbacks_.user, scope.token, state.value, &output));
            if (result == SearchSourceStatus::ready)
                result = output.goal <= 1 ? sourceCode(output.status) : SearchSourceStatus::invalid;
            return {scope.status(result), output.goal != 0, output.heuristic};
        } catch (const std::bad_alloc&) {
            return {SearchSourceStatus::allocationFailure, false, 0};
        } catch (...) {
            return {SearchSourceStatus::callbackFailure, false, 0};
        }
    }
    SearchSourceStatus
    expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) override {
        SourceScope scope(context, &sink);
        if (!scope.token)
            return scope.failure;
        uint32_t output = rgnSearchSourceInvalid;
        try {
            const auto code =
                callbackCode(callbacks_.expand(callbacks_.user, scope.token, state.value, &output));
            return scope.status(code == SearchSourceStatus::ready ? sourceCode(output) : code);
        } catch (const std::bad_alloc&) {
            return SearchSourceStatus::allocationFailure;
        } catch (...) {
            return SearchSourceStatus::callbackFailure;
        }
    }
    std::optional<SearchStatus> metadataFailure() const noexcept {
        return metadataFailure_;
    }

private:
    RgnSearchSpace callbacks_;
    mutable std::optional<SearchStatus> metadataFailure_;
};
}
struct RgnSearchQuery {
    const std::thread::id owner = std::this_thread::get_id();
    rgn::WorkBudget work;
    Source source;
    rgn::QuotaResource outputMemory;
    std::shared_ptr<const rgn::SearchRegistry> registry;
    std::unique_ptr<rgn::SearchQuery> query;
    std::optional<rgn::SearchStatus> failure;
    explicit RgnSearchQuery(const RgnSearchOpenInput& input)
        : work(input.work), source(input.source),
          outputMemory(input.maximumOutputBytes, *std::pmr::new_delete_resource()) {}
};
namespace {
RgnStatus accessQuery(const RgnSearchQuery* query) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!query)
        return rgnInvalid;
    return query->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
SearchReport report(const RgnSearchQuery& owner, RgnSearchReport& output) noexcept {
    auto value = owner.query->report();
    if (owner.failure)
        value.status = *owner.failure;
    if (const auto failure = owner.source.metadataFailure())
        value.status = *failure;
    writeReport(value, output);
    output.outputPeakBytes = owner.outputMemory.peak();
    output.transportControlBytes = sizeof(RgnSearchQuery);
    return value;
}
}
namespace {
RgnStatus openQuery(const RgnSearchOpenInput* input,
                    RgnSearchQuery** handle,
                    RgnSearchReport* output,
                    std::shared_ptr<const SearchRegistry> selected = {}) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->status = rgnSearchInvalidSource;
    if (!input || !input->source.revision || !input->source.evaluate || !input->source.expand
        || !input->source.exhaustion || !input->strategy.data || !input->strategy.bytes
        || input->strategy.bytes > input->maximumKeyBytes
        || input->strategy.bytes > std::numeric_limits<std::size_t>::max())
        return rgnInvalid;
    CallGuard guard;
    try {
        auto owner = std::make_unique<RgnSearchQuery>(*input);
        // K key bytes: O(K) bounded setup work/storage. Native registry lookup
        // and factory/control allocations are separate from query payload caps.
        if (!owner->work.consume(input->strategy.bytes)) {
            output->status = rgnSearchWorkLimit;
            output->statistics.work = owner->work.used();
            return rgnWorkLimit;
        }
        output->statistics.work = owner->work.used();
        const std::string key(input->strategy.data, input->strategy.bytes);
        owner->registry = std::move(selected);
        std::optional<SearchRegistry> integrated;
        if (!owner->registry)
            integrated.emplace();
        const auto& registry = owner->registry ? *owner->registry : *integrated;
        auto created = registry.create(key,
                                       owner->source,
                                       {input->initial},
                                       owner->work,
                                       {input->limits.maximumStates,
                                        input->limits.maximumQueuedEntries,
                                        input->limits.maximumBytes},
                                       *std::pmr::new_delete_resource());
        if (const auto failure = owner->source.metadataFailure()) {
            output->status = static_cast<uint32_t>(*failure);
            return wire(*failure);
        }
        if (!created.query) {
            if (created.status == SearchCreationStatus::allocationFailure) {
                output->status = rgnSearchAllocationFailure;
                return rgnAllocationFailure;
            }
            if (created.status == SearchCreationStatus::callbackFailure) {
                output->status = rgnSearchCallbackFailure;
                return rgnCallbackFailure;
            }
            if (created.status == SearchCreationStatus::unknownStrategy) {
                output->status = rgnSearchUnsupported;
                return rgnUnsupported;
            }
            return rgnInvalid;
        }
        owner->query = std::move(created.query);
        (void)report(*owner, *output);
        *handle = owner.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        output->status = rgnSearchAllocationFailure;
        return rgnAllocationFailure;
    } catch (...) {
        output->status = rgnSearchCallbackFailure;
        return rgnCallbackFailure;
    }
}
}
extern "C" RgnStatus
rgnSearchOpen(const RgnSearchOpenInput* input, RgnSearchQuery** handle, RgnSearchReport* output) {
    return openQuery(input, handle, output);
}
extern "C" RgnStatus rgnSearchOpenWithRegistry(const RgnSearchRegistry* registry,
                                               const RgnSearchOpenInput* input,
                                               RgnSearchQuery** handle,
                                               RgnSearchReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->status = rgnSearchInvalidSource;
    std::shared_ptr<const SearchRegistry> selected;
    if (const auto status = shareRegistry(registry, selected); status != rgnReady)
        return status;
    return openQuery(input, handle, output, std::move(selected));
}
extern "C" RgnStatus rgnSearchQueryRead(const RgnSearchQuery* owner, RgnSearchReport* output) {
    if (const auto status = accessQuery(owner); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    (void)report(*owner, *output);
    return rgnReady;
}
extern "C" RgnStatus
rgnSearchQueryAdvance(RgnSearchQuery* owner, uint64_t maximumExpansions, RgnSearchReport* output) {
    if (const auto status = accessQuery(owner); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    CallGuard guard;
    try {
        if (!owner->failure && !owner->source.metadataFailure())
            (void)owner->query->advance(maximumExpansions);
        return queryStatus(report(*owner, *output).status);
    } catch (const std::bad_alloc&) {
        owner->failure = SearchStatus::allocationFailure;
    } catch (...) {
        owner->failure = SearchStatus::callbackFailure;
    }
    return queryStatus(report(*owner, *output).status);
}
extern "C" RgnStatus rgnSearchQueryCancel(RgnSearchQuery* owner, RgnSearchReport* output) {
    if (const auto status = accessQuery(owner); status != rgnReady)
        return status;
    if (!output)
        return rgnInvalid;
    CallGuard guard;
    owner->query->cancel();
    (void)report(*owner, *output);
    return rgnReady;
}
extern "C" RgnStatus rgnSearchQueryCopyPath(RgnSearchQuery* owner,
                                            RgnSearchPathStep* output,
                                            uint64_t capacity,
                                            uint64_t* count,
                                            RgnSearchReport* diagnostics) {
    if (const auto status = accessQuery(owner); status != rgnReady)
        return status;
    if (!count || !diagnostics || (!output && capacity))
        return rgnInvalid;
    *count = 0;
    CallGuard guard;
    auto current = report(*owner, *diagnostics);
    if (current.status != SearchStatus::found)
        return rgnAbsent;
    *count = current.pathSize;
    if (capacity < current.pathSize)
        return rgnRefused;
    try {
        // P steps: O(P) time and O(P) temporary native staging, bounded by
        // maximumOutputBytes. No caller write precedes complete native copy;
        // output credits use the original grant. Graph/VM/allocator costs excluded.
        std::pmr::vector<SearchPathStep> path(&owner->outputMemory);
        path.resize(current.pathSize);
        const auto copied = owner->query->copyPath(path);
        current = report(*owner, *diagnostics);
        if (copied != SearchCopyStatus::copied && current.status != SearchStatus::found)
            return queryStatus(current.status);
        if (const auto failure = owner->source.metadataFailure())
            return wire(*failure);
        if (copied != SearchCopyStatus::copied) {
            if (copied == SearchCopyStatus::workLimit)
                return rgnWorkLimit;
            if (copied == SearchCopyStatus::stale)
                return rgnStale;
            return rgnAbsent;
        }
        for (std::size_t i = 0; i < path.size(); ++i) {
            const auto& step = path[i];
            output[i] = {step.state.value,
                         step.action ? step.action->value : 0,
                         step.cost,
                         step.action ? 1U : 0U,
                         0};
        }
        return rgnReady;
    } catch (const std::bad_alloc&) {
        (void)report(*owner, *diagnostics);
        return owner->outputMemory.allocationFailed() ? rgnAllocationFailure : rgnMemoryLimit;
    } catch (...) {
        return rgnCallbackFailure;
    }
}
extern "C" RgnStatus rgnSearchQueryDestroy(RgnSearchQuery* owner) {
    if (const auto status = accessQuery(owner); status != rgnReady)
        return status;
    CallGuard guard;
    delete owner;
    return rgnReady;
}
extern "C" RgnStatus rgnSearchEmit(uint64_t token, const RgnSearchTransition* input) {
    auto* scope = sourceScope(token);
    if (!scope)
        return rgnStale;
    if (!input || input->reserved || !scope->sink || scope->stopped) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    if (!scope->context.work.consume(1))
        return rgnWorkLimit;
    try {
        if (!scope->sink->offer({{input->target}, {input->action}, input->cost, input->priority})) {
            scope->stopped = true;
            return rgnRefused;
        }
        return rgnReady;
    } catch (const std::bad_alloc&) {
        scope->failure = SearchSourceStatus::memoryLimit;
        return rgnMemoryLimit;
    } catch (...) {
        scope->failure = SearchSourceStatus::callbackFailure;
        return rgnCallbackFailure;
    }
}
extern "C" RgnStatus rgnSearchRemaining(uint64_t token, uint64_t* output) {
    auto* scope = sourceScope(token);
    if (!scope)
        return rgnStale;
    if (!output)
        return rgnInvalid;
    *output = scope->context.work.limit() - scope->context.work.used();
    return rgnReady;
}
extern "C" RgnStatus rgnSearchConsume(uint64_t token, uint64_t credits) {
    auto* scope = sourceScope(token);
    if (!scope)
        return rgnStale;
    return scope->context.work.consume(credits) ? rgnReady : rgnWorkLimit;
}
extern "C" RgnStatus
rgnSearchScratchAllocate(uint64_t token, uint64_t bytes, uint64_t alignment, void** output) {
    auto* scope = sourceScope(token);
    if (!scope)
        return rgnStale;
    if (!output || !bytes || !std::has_single_bit(alignment)
        || bytes > std::numeric_limits<std::size_t>::max()
        || alignment > std::numeric_limits<std::size_t>::max()) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    *output = nullptr;
    try {
        *output = scope->scratch.allocate(bytes, alignment);
        return rgnReady;
    } catch (const QuotaResource::LimitExceeded&) {
        scope->failure = SearchSourceStatus::memoryLimit;
        return rgnMemoryLimit;
    } catch (const std::bad_alloc&) {
        scope->failure = SearchSourceStatus::allocationFailure;
        return rgnAllocationFailure;
    } catch (...) {
        scope->failure = SearchSourceStatus::callbackFailure;
        return rgnCallbackFailure;
    }
}
