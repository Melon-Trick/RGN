// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "search_delegation.h"
#include "search_support.h"
#include "plan.h"
#include "borrow_token.h"
#include <vector>
namespace rgn_java::search_wire {
using namespace rgn;

struct SearchDelegation::Frame {
    Ledger& ledger;
    uint64_t depth;
    uint64_t expansions;
    Frame* previous;
    Frame(SearchDelegation& owner, uint64_t remaining)
        : ledger(*owner.ledger_), depth(owner.depth_ + 1), expansions(remaining), previous(active) {
        active = this;
    }
    ~Frame() {
        active = previous;
    }
};
thread_local SearchDelegation::Frame* SearchDelegation::active{};
SearchDelegation::SearchDelegation(const SearchRegistry& registry,
                                   RgnSearchDelegationLimits config,
                                   SearchSpace& source,
                                   SearchState initial,
                                   WorkBudget& work,
                                   SearchLimits limits,
                                   QuotaResource& memory)
    : registry_(registry), source_(source), initial_(initial), work_(work), limits_(limits),
      memory_(memory), local_{config}, ledger_(active ? &active->ledger : &local_),
      depth_(active ? active->depth : 0),
      creationExpansions_(active ? active->expansions : UINT64_MAX), children_(&memory) {}
// Q children: cached aggregates make record/report O(1) time/extra storage.
// Child calculations/lookup/copy and allocator/host costs remain separate.
void SearchDelegation::record(const SearchReport& before, const SearchReport& after) noexcept {
    states_ = states_ - before.statistics.states + after.statistics.states;
    queued_ = queued_ - before.statistics.queued + after.statistics.queued;
    controlBytes_ = controlBytes_ - before.statistics.controlBytes + after.statistics.controlBytes;
}
RgnStatus delegatedFailure(SourceScope& scope, RgnStatus status) noexcept {
    if (status != rgnReady && scope.failure == SearchSourceStatus::ready)
        scope.failure = callbackCode(status);
    return status;
}
void delegatedReport(const SearchReport& value, RgnSearchReport& output) noexcept {
    const auto& stats = value.statistics;
    output = {{value.revision.identity, value.revision.revision},
              static_cast<uint32_t>(value.status),
              0,
              value.pathSize,
              value.cost,
              {stats.work,
               stats.sourceCalls,
               stats.expansions,
               stats.generated,
               stats.staleEntries,
               stats.states,
               stats.queued,
               stats.residentBytes,
               stats.peakBytes,
               stats.controlBytes},
              0,
              0};
}
void accountDelegate(SourceScope& scope,
                     const SearchReport& before,
                     const SearchReport& after) noexcept {
    scope.sourceCalls += after.statistics.sourceCalls - before.statistics.sourceCalls;
    scope.expansions += after.statistics.expansions - before.statistics.expansions;
    scope.generated += after.statistics.generated - before.statistics.generated;
    switch (after.status) {
        case SearchStatus::inProgress:
        case SearchStatus::found:
        case SearchStatus::noPath:
        case SearchStatus::cancelled:
            break;
        case SearchStatus::stateLimit:
            scope.failure = SearchSourceStatus::stateLimit;
            break;
        default:
            scope.failure = callbackCode(queryStatus(after.status));
            break;
    }
}
struct DelegateBusy {
    SourceScope& scope;
    explicit DelegateBusy(SourceScope& value) : scope(value) {
        scope.sourceBusy = true;
    }
    ~DelegateBusy() {
        scope.sourceBusy = false;
    }
};
RgnStatus SearchDelegation::create(SourceScope& scope,
                                   RgnSearchKey key,
                                   const RgnSearchLimits* limits,
                                   uint64_t* id,
                                   RgnSearchReport* output) {
    if (!scope.mayDelegateCreate || !id || !output || !limits || !key.data || !key.bytes
        || key.bytes > PTRDIFF_MAX)
        return delegatedFailure(scope, rgnInvalid);
    *id = 0;
    *output = {};
    const auto& caps = ledger_->limits;
    if (key.bytes > caps.maximumKeyBytes || ledger_->created >= caps.maximumQueries
        || depth_ >= caps.maximumDepth)
        return delegatedFailure(scope, rgnMemoryLimit);
    if (limits->maximumStates > limits_.maximumStates - reservedStates_
        || limits->maximumQueuedEntries > limits_.maximumQueuedEntries - reservedQueued_
        || limits->maximumBytes > limits_.maximumBytes)
        return delegatedFailure(scope, rgnMemoryLimit);
    if (!work_.consume(1) || !work_.consume(key.bytes))
        return delegatedFailure(scope, rgnWorkLimit);
    const auto childId = borrowToken();
    if (!childId)
        return delegatedFailure(scope, rgnNumericRange);
    ++ledger_->created;
    reservedStates_ += limits->maximumStates;
    reservedQueued_ += limits->maximumQueuedEntries;
    // Q creations: O(Q) stable list storage under the parent's PMR quota. Each
    // query's allocations flow through this same quota; controls outside PMR
    // are separately reported/bounded by Q. Failed attempts do not renew caps.
    children_.push_back({childId, {}});
    auto& child = children_.back();
    try {
        const DelegateBusy busy(scope);
        const Frame creation(*this, scope.maximumExpansions - scope.expansions);
        auto created = registry_.create(
            std::string_view(key.data, key.bytes),
            source_,
            initial_,
            work_,
            {limits->maximumStates, limits->maximumQueuedEntries, limits->maximumBytes},
            memory_);
        if (created.status != SearchCreationStatus::ready) {
            children_.pop_back();
            return delegatedFailure(
                scope,
                created.status == SearchCreationStatus::unknownStrategy     ? rgnUnsupported
                : created.status == SearchCreationStatus::allocationFailure ? rgnAllocationFailure
                : created.status == SearchCreationStatus::callbackFailure   ? rgnCallbackFailure
                                                                            : rgnInvalid);
        }
        child.query = std::move(created.query);
        const auto report = child.query->report();
        record({}, report);
        accountDelegate(scope, {}, report);
        delegatedReport(report, *output);
        *id = childId;
        return rgnReady;
    } catch (...) {
        children_.pop_back();
        throw;
    }
}
RgnStatus SearchDelegation::operate(SourceScope& scope,
                                    uint64_t id,
                                    Operation operation,
                                    uint64_t value,
                                    RgnSearchPathStep* output,
                                    uint64_t* count,
                                    RgnSearchReport* report) {
    // Q owned children: O(Q) lookup, O(1) temporary controls. No global handles
    // or address dereference supplied by a host. Copy adds O(P) staging below.
    auto child = children_.begin();
    while (child != children_.end() && child->id != id)
        ++child;
    if (child == children_.end() || !report)
        return delegatedFailure(scope, rgnInvalid);
    const DelegateBusy busy(scope);
    auto& query = *child->query;
    const auto before = query.report();
    auto after = before;
    if (operation == Operation::advance) {
        if (value > scope.maximumExpansions - scope.expansions)
            return delegatedFailure(scope, rgnInvalid);
        after = query.advance(value);
    } else if (operation == Operation::cancel) {
        query.cancel();
        after = query.report();
    } else if (operation == Operation::copy) {
        if (!count)
            return delegatedFailure(scope, rgnInvalid);
        *count = before.status == SearchStatus::found ? before.pathSize : 0;
        delegatedReport(before, *report);
        if (before.status != SearchStatus::found || value < before.pathSize)
            return rgnRefused;
        if (!output)
            return delegatedFailure(scope, rgnInvalid);
        // P steps: O(P) bounded staging/copy under parent bytes. The child's
        // own validation/copy/work remain charged; no partial host writes.
        std::pmr::vector<SearchPathStep> path(&memory_);
        path.resize(before.pathSize);
        const auto copied = query.copyPath(path);
        after = query.report();
        record(before, after);
        accountDelegate(scope, before, after);
        delegatedReport(after, *report);
        if (copied != SearchCopyStatus::copied)
            return queryStatus(after.status) == rgnReady ? rgnRefused : queryStatus(after.status);
        for (std::size_t i = 0; i < path.size(); ++i) {
            const auto& step = path[i];
            output[i] = {step.state.value,
                         step.action ? step.action->value : 0,
                         step.cost,
                         step.action ? 1U : 0U,
                         0};
        }
        return rgnReady;
    }
    record(before, after);
    accountDelegate(scope, before, after);
    delegatedReport(after, *report);
    return rgnReady;
}

}
namespace {
using namespace rgn_java;
using namespace rgn_java::search_wire;
}

namespace {
template <class Operation>
RgnStatus delegatedCall(uint64_t token, Operation operation) noexcept {
    auto* scope = sourceScope(token);
    if (!scope)
        return rgnStale;
    if (scope->failure != rgn::SearchSourceStatus::ready)
        return rgn_java::wire(scope->status(scope->failure));
    if (scope->sourceBusy)
        return delegatedFailure(*scope, rgnInvalid);
    if (!scope->delegation)
        return delegatedFailure(*scope, rgnInvalid);
    try {
        return operation(*scope->delegation, *scope);
    } catch (const std::bad_alloc&) {
        return delegatedFailure(*scope, rgnAllocationFailure);
    } catch (...) {
        return delegatedFailure(*scope, rgnCallbackFailure);
    }
}
}
extern "C" RgnStatus rgnSearchDelegateCreate(uint64_t token,
                                             RgnSearchKey key,
                                             const RgnSearchLimits* limits,
                                             uint64_t* child,
                                             RgnSearchReport* output) {
    return delegatedCall(token, [&](auto& owner, auto& scope) {
        return owner.create(scope, key, limits, child, output);
    });
}
extern "C" RgnStatus
rgnSearchDelegateRead(uint64_t token, uint64_t child, RgnSearchReport* output) {
    return delegatedCall(token, [&](auto& owner, auto& scope) {
        return owner.operate(
            scope, child, SearchDelegation::Operation::read, 0, nullptr, nullptr, output);
    });
}
extern "C" RgnStatus rgnSearchDelegateAdvance(uint64_t token,
                                              uint64_t child,
                                              uint64_t maximumExpansions,
                                              RgnSearchReport* output) {
    return delegatedCall(token, [&](auto& owner, auto& scope) {
        return owner.operate(scope,
                             child,
                             SearchDelegation::Operation::advance,
                             maximumExpansions,
                             nullptr,
                             nullptr,
                             output);
    });
}
extern "C" RgnStatus
rgnSearchDelegateCancel(uint64_t token, uint64_t child, RgnSearchReport* output) {
    return delegatedCall(token, [&](auto& owner, auto& scope) {
        return owner.operate(
            scope, child, SearchDelegation::Operation::cancel, 0, nullptr, nullptr, output);
    });
}
extern "C" RgnStatus rgnSearchDelegateCopyPath(uint64_t token,
                                               uint64_t child,
                                               RgnSearchPathStep* output,
                                               uint64_t capacity,
                                               uint64_t* count,
                                               RgnSearchReport* report) {
    return delegatedCall(token, [&](auto& owner, auto& scope) {
        return owner.operate(
            scope, child, SearchDelegation::Operation::copy, capacity, output, count, report);
    });
}
