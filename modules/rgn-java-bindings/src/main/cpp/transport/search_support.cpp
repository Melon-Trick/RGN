// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "search_support.h"
#include "borrow_token.h"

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
static RgnSearchStatistics statistics(const SearchStatistics& value) noexcept {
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
                         SearchSpace* input,
                         std::pmr::memory_resource* retained)
    : context(value), token(borrowToken()), previous(activeSource), source(input),
      workspace(retained) {
    activeSource = this;
    if (!token)
        failure = SearchSourceStatus::numericRange;
}
SourceScope::~SourceScope() {
    activeSource = previous;
}
void SourceScope::endCallback() noexcept {
    callbackActive = false;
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
using rgn_java::search_wire::sourceScope;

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
