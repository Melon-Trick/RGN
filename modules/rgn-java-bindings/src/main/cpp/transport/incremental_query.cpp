// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include "search_query.h"
#include "incremental_registry.h"
#include <rgn/planning/incremental_search.h>
#include <rgn/support/quota_resource.h>
#include <limits>
#include <optional>
#include <string>

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::search_wire;
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::accepted) == rgnIncrementalAccepted);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::busy) == rgnIncrementalBusy);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::terminal) == rgnIncrementalTerminal);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::invalidUpdate)
              == rgnIncrementalInvalidUpdate);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::requiresRestart)
              == rgnIncrementalRequiresRestart);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::refused) == rgnIncrementalRefused);
static_assert(static_cast<uint32_t>(SearchChangeStatus::ready) == rgnSearchChangesReady);
static_assert(static_cast<uint32_t>(SearchChangeStatus::invalidRevision)
              == rgnSearchChangesInvalidRevision);
static_assert(static_cast<uint32_t>(SearchChangeStatus::stateLimit) == rgnSearchChangesStateLimit);
static_assert(static_cast<uint32_t>(SearchChangeStatus::workLimit) == rgnSearchChangesWorkLimit);
static_assert(static_cast<uint32_t>(SearchChangeStatus::memoryLimit)
              == rgnSearchChangesMemoryLimit);
static_assert(static_cast<uint32_t>(SearchChangeStatus::allocationFailure)
              == rgnSearchChangesAllocationFailure);
static_assert(static_cast<uint32_t>(SearchChangeStatus::resourceFailure)
              == rgnSearchChangesResourceFailure);
class Graph final : public RevisableSearchGraph {
public:
    explicit Graph(RgnRevisableGraph callbacks) : callbacks_(callbacks) {}
    SourceRevision revision() const noexcept override {
        try {
            auto value = callbacks_.revision(callbacks_.user);
            if (!value.identity || !value.revision)
                failure_ = SearchStatus::invalidSource;
            return rgn_java::revision(value);
        } catch (...) {
            failure_ = SearchStatus::callbackFailure;
            return {};
        }
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        try {
            return sourceCode(callbacks_.exhaustion(callbacks_.user));
        } catch (...) {
            failure_ = SearchStatus::callbackFailure;
            return SearchSourceStatus::callbackFailure;
        }
    }
    SearchPresence presence(SearchState state, WorkContext& context) const override {
        SourceScope scope(context);
        if (!scope.token)
            return {scope.failure, false};
        RgnSearchPresence result{rgnSearchSourceInvalid, 0};
        try {
            auto code = callbackCode(
                callbacks_.presence(callbacks_.user, scope.token, state.value, &result));
            if (code == SearchSourceStatus::ready)
                code =
                    result.present <= 1 ? sourceCode(result.status) : SearchSourceStatus::invalid;
            return {scope.status(code), result.present != 0};
        } catch (const std::bad_alloc&) {
            return {SearchSourceStatus::allocationFailure, false};
        } catch (...) {
            return {SearchSourceStatus::callbackFailure, false};
        }
    }
    SearchSourceStatus arcs(SearchState state,
                            SearchAdjacency adjacency,
                            SearchArcSink& sink,
                            WorkContext& context) const override {
        SourceScope scope(context);
        scope.arcSink = &sink;
        if (!scope.token)
            return scope.failure;
        uint32_t result = rgnSearchSourceInvalid;
        try {
            auto code = callbackCode(callbacks_.arcs(
                callbacks_.user,
                scope.token,
                state.value,
                adjacency == SearchAdjacency::outgoing ? rgnSearchOutgoing : rgnSearchIncoming,
                &result));
            return scope.status(code == SearchSourceStatus::ready ? sourceCode(result) : code);
        } catch (const std::bad_alloc&) {
            return SearchSourceStatus::allocationFailure;
        } catch (...) {
            return SearchSourceStatus::callbackFailure;
        }
    }
    SearchBound estimate(SearchState from, SearchState to, WorkContext& context) const override {
        SourceScope scope(context);
        if (!scope.token)
            return {scope.failure, 0};
        RgnSearchBound result{rgnSearchSourceInvalid, 0, 0};
        try {
            auto code = callbackCode(
                callbacks_.estimate(callbacks_.user, scope.token, from.value, to.value, &result));
            if (code == SearchSourceStatus::ready)
                code = !result.reserved ? sourceCode(result.status) : SearchSourceStatus::invalid;
            return {scope.status(code), result.value};
        } catch (const std::bad_alloc&) {
            return {SearchSourceStatus::allocationFailure, 0};
        } catch (...) {
            return {SearchSourceStatus::callbackFailure, 0};
        }
    }
    std::optional<SearchStatus> failure() const noexcept {
        return failure_;
    }

private:
    RgnRevisableGraph callbacks_;
    mutable std::optional<SearchStatus> failure_;
};
bool valid(const RgnRevisableGraph& graph) noexcept {
    return graph.revision && graph.presence && graph.arcs && graph.estimate && graph.exhaustion;
}
IncrementalSearchRequest request(const RgnIncrementalRequest& input) noexcept {
    return {{input.initial}, {input.terminal}, rgn_java::revision(input.revision)};
}
template <class T>
RgnStatus access(const T* owner) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!owner)
        return rgnInvalid;
    return owner->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
}
struct RgnSearchChanges {
    const std::thread::id owner = std::this_thread::get_id();
    std::optional<rgn::SearchChangeSet> value;
    RgnSearchChangesReport report{};
};
struct RgnIncrementalQuery {
    const std::thread::id owner = std::this_thread::get_id();
    std::unique_ptr<rgn::WorkBudget> work;
    std::unique_ptr<rgn::WorkBudget> uncertainWork;
    std::shared_ptr<Graph> graph;
    rgn::QuotaResource outputMemory;
    std::optional<rgn::SearchStatus> failure;
    std::shared_ptr<const rgn::IncrementalSearchRegistry> registry;
    // Session retires first, before every grant/graph/upstream it may borrow.
    std::unique_ptr<rgn::IncrementalSearchSession> session;
    explicit RgnIncrementalQuery(const RgnIncrementalOpenInput& input)
        : work(std::make_unique<rgn::WorkBudget>(input.work)),
          graph(std::make_shared<Graph>(input.graph)),
          outputMemory(input.maximumOutputBytes, *std::pmr::new_delete_resource()) {}
};
void rgn_java::incremental_wire::writeReport(const rgn::IncrementalSearchReport& value,
                                             RgnIncrementalReport& output) noexcept {
    output = {};
    rgn_java::search_wire::writeReport(value.search, output.search);
    output.graph = {value.graph.identity, value.graph.revision};
    output.episode = value.episode;
    output.totalWork = value.totalWork;
    output.peakScratchBytes = value.peakScratchBytes;
    output.pendingChangedStates = value.pendingChangedStates;
}
namespace {
IncrementalSearchReport report(const RgnIncrementalQuery& owner,
                               RgnIncrementalReport& output) noexcept {
    auto value = owner.session->report();
    if (owner.failure)
        value.search.status = *owner.failure;
    if (auto failure = owner.graph->failure())
        value.search.status = *failure;
    incremental_wire::writeReport(value, output);
    output.search.outputPeakBytes = owner.outputMemory.peak();
    output.search.transportControlBytes =
        sizeof(RgnIncrementalQuery) + sizeof(Graph) + sizeof(WorkBudget);
    if (owner.uncertainWork)
        output.search.transportControlBytes += sizeof(WorkBudget);
    output.grantWork = owner.work->used();
    return value;
}
RgnStatus changeStatus(SearchChangeStatus status) noexcept {
    switch (status) {
        case SearchChangeStatus::ready:
            return rgnReady;
        case SearchChangeStatus::invalidRevision:
            return rgnInvalid;
        case SearchChangeStatus::stateLimit:
            return rgnRefused;
        case SearchChangeStatus::workLimit:
            return rgnWorkLimit;
        case SearchChangeStatus::memoryLimit:
            return rgnMemoryLimit;
        case SearchChangeStatus::allocationFailure:
            return rgnAllocationFailure;
        case SearchChangeStatus::resourceFailure:
            return rgnNativeFailure;
    }
    return rgnNativeFailure;
}
}
extern "C" RgnStatus rgnSearchArcEmit(uint64_t token, const RgnSearchArc* input) {
    auto* scope = sourceScope(token);
    if (!scope)
        return rgnStale;
    if (!input || input->reserved || !scope->arcSink || scope->stopped) {
        scope->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    if (!scope->context.work.consume(1))
        return rgnWorkLimit;
    try {
        if (!scope->arcSink->offer(
                {{input->from}, {input->target}, {input->action}, input->cost, input->priority})) {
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
extern "C" RgnStatus rgnSearchChangesCreate(const RgnSearchChangesInput* input,
                                            RgnSearchChanges** handle,
                                            RgnSearchChangesReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->status = rgnSearchChangesInvalidRevision;
    if (!input || (!input->states && input->count))
        return rgnInvalid;
    output->inputStates = input->count;
    if (input->count > input->maximumInputStates) {
        output->status = rgnSearchChangesStateLimit;
        return rgnRefused;
    }
    if (input->count > input->maximumInputBytes / sizeof(SearchState)
        || input->count > std::numeric_limits<std::size_t>::max() / sizeof(SearchState)) {
        output->status = rgnSearchChangesMemoryLimit;
        return rgnMemoryLimit;
    }
    CallGuard guard;
    WorkBudget work(input->work);
    try {
        // N input IDs: O(N) conversion time/temporary bytes, explicitly capped
        // before allocation. Native builder adds its bounded sort/dedup costs;
        // input and native retained/temporary payload quotas are independent.
        if (!work.consume(input->count)) {
            output->status = rgnSearchChangesWorkLimit;
            return rgnWorkLimit;
        }
        auto states = std::make_unique<SearchState[]>(input->count);
        for (uint64_t i = 0; i < input->count; ++i)
            states[i] = {input->states[i]};
        output->inputBytes = input->count * sizeof(SearchState);
        auto built = SearchChangeSetBuilder()
                         .states({states.get(), static_cast<std::size_t>(input->count)})
                         .build(rgn_java::revision(input->from),
                                rgn_java::revision(input->to),
                                {input->maximumInputStates, input->maximumBytes},
                                work,
                                *std::pmr::new_delete_resource());
        const auto& stats = built.statistics;
        output->status = static_cast<uint32_t>(built.status);
        output->work = work.used();
        output->changedStates = stats.changedStates;
        output->residentBytes = stats.residentBytes;
        output->peakBytes = stats.peakBytes;
        output->quotaControlBytes = stats.quotaControlBytes;
        output->transportControlBytes = sizeof(RgnSearchChanges);
        if (!built.changes)
            return changeStatus(built.status);
        auto owner = std::make_unique<RgnSearchChanges>();
        owner->value = std::move(built.changes);
        owner->report = *output;
        *handle = owner.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        output->status = rgnSearchChangesAllocationFailure;
        output->work = work.used();
        return rgnAllocationFailure;
    } catch (...) {
        output->status = rgnSearchChangesResourceFailure;
        output->work = work.used();
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnSearchChangesInspect(const RgnSearchChanges* owner,
                                             RgnSearchChangesReport* output) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    if (!output)
        return rgnInvalid;
    *output = owner->report;
    return rgnReady;
}
extern "C" RgnStatus rgnSearchChangesDestroy(RgnSearchChanges* owner) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    CallGuard guard;
    delete owner;
    return rgnReady;
}
namespace {
RgnStatus openIncremental(const RgnIncrementalOpenInput* input,
                          RgnIncrementalQuery** handle,
                          RgnIncrementalReport* output,
                          std::shared_ptr<const IncrementalSearchRegistry> selected = {}) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->search.status = rgnSearchInvalidSource;
    if (!input || !valid(input->graph) || !input->strategy.data || !input->strategy.bytes
        || input->strategy.bytes > input->maximumKeyBytes
        || input->strategy.bytes > std::numeric_limits<std::size_t>::max())
        return rgnInvalid;
    CallGuard guard;
    try {
        auto owner = std::make_unique<RgnIncrementalQuery>(*input);
        // K bytes: O(K) bounded setup credits/copy. Registry controls and graph
        // host storage are separate from algorithm payload quotas; no graph copy.
        if (!owner->work->consume(input->strategy.bytes)) {
            output->search.status = rgnSearchWorkLimit;
            return rgnWorkLimit;
        }
        const std::string key(input->strategy.data, input->strategy.bytes);
        owner->registry = std::move(selected);
        std::optional<IncrementalSearchRegistry> integrated;
        if (!owner->registry)
            integrated.emplace();
        const auto& registry = owner->registry ? *owner->registry : *integrated;
        auto made = registry.create(key,
                                    owner->graph,
                                    request(input->request),
                                    {input->limits.maximumStates,
                                     input->limits.maximumQueuedEntries,
                                     input->limits.maximumRetainedBytes,
                                     input->limits.maximumScratchBytes,
                                     input->limits.maximumChangedStates},
                                    *owner->work,
                                    *std::pmr::new_delete_resource());
        output->grantWork = owner->work->used();
        if (auto failure = owner->graph->failure()) {
            output->search.status = static_cast<uint32_t>(*failure);
            return wire(*failure);
        }
        if (!made.session) {
            if (made.status == IncrementalCreationStatus::unknownStrategy) {
                output->search.status = rgnSearchUnsupported;
                return rgnUnsupported;
            }
            if (made.status == IncrementalCreationStatus::allocationFailure) {
                output->search.status = rgnSearchAllocationFailure;
                return rgnAllocationFailure;
            }
            if (made.status == IncrementalCreationStatus::callbackFailure) {
                output->search.status = rgnSearchCallbackFailure;
                return rgnCallbackFailure;
            }
            return rgnInvalid;
        }
        owner->session = std::move(made.session);
        (void)report(*owner, *output);
        *handle = owner.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        output->search.status = rgnSearchAllocationFailure;
        return rgnAllocationFailure;
    } catch (...) {
        output->search.status = rgnSearchCallbackFailure;
        return rgnCallbackFailure;
    }
}
}
extern "C" RgnStatus rgnIncrementalOpen(const RgnIncrementalOpenInput* input,
                                        RgnIncrementalQuery** handle,
                                        RgnIncrementalReport* output) {
    return openIncremental(input, handle, output);
}
extern "C" RgnStatus rgnIncrementalOpenWithRegistry(const RgnIncrementalRegistry* registry,
                                                    const RgnIncrementalOpenInput* input,
                                                    RgnIncrementalQuery** handle,
                                                    RgnIncrementalReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->search.status = rgnSearchInvalidSource;
    std::shared_ptr<const IncrementalSearchRegistry> selected;
    if (auto status = rgn_java::incremental_wire::shareRegistry(registry, selected);
        status != rgnReady)
        return status;
    return openIncremental(input, handle, output, std::move(selected));
}
extern "C" RgnStatus rgnIncrementalRead(const RgnIncrementalQuery* owner,
                                        RgnIncrementalReport* output) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    if (!output)
        return rgnInvalid;
    (void)report(*owner, *output);
    return rgnReady;
}
extern "C" RgnStatus
rgnIncrementalAdvance(RgnIncrementalQuery* owner, uint64_t steps, RgnIncrementalReport* output) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    if (!output)
        return rgnInvalid;
    CallGuard guard;
    try {
        if (!owner->failure && !owner->graph->failure())
            (void)owner->session->advance(steps);
    } catch (const std::bad_alloc&) {
        owner->failure = SearchStatus::allocationFailure;
    } catch (...) {
        owner->failure = SearchStatus::callbackFailure;
    }
    return queryStatus(report(*owner, *output).search.status);
}
namespace {
RgnStatus mutate(RgnIncrementalQuery* owner,
                 const RgnRevisableGraph* graph,
                 const RgnSearchChanges* changes,
                 const RgnIncrementalRequest* input,
                 uint64_t work,
                 RgnIncrementalUpdateReport* output,
                 unsigned operation) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    if (!output || !input || (operation == 0 && (!graph || !valid(*graph))))
        return rgnInvalid;
    if (operation == 0) {
        if (auto code = access(changes); code != rgnReady)
            return code;
    }
    *output = {};
    auto previous = report(*owner, output->current);
    if (owner->failure || owner->graph->failure()) {
        output->status = rgnIncrementalTerminal;
        output->problem = static_cast<uint32_t>(previous.search.status);
        return queryStatus(previous.search.status);
    }
    CallGuard guard;
    std::unique_ptr<WorkBudget> candidate;
    try {
        candidate = std::make_unique<WorkBudget>(work);
        auto next = operation == 0 ? std::make_shared<Graph>(*graph) : owner->graph;
        IncrementalSearchUpdate updated;
        if (operation == 0)
            updated = owner->session->update(next, *changes->value, request(*input), *candidate);
        else if (operation == 1)
            updated = owner->session->reanchor(request(*input), *candidate);
        else
            updated = owner->session->refresh(request(*input), *candidate);
        output->status = static_cast<uint32_t>(updated.status);
        output->problem = static_cast<uint32_t>(updated.problem);
        output->work = candidate->used();
        const auto metadataFailure = next->failure();
        if (updated.accepted()) {
            owner->graph = std::move(next);
            owner->work = std::move(candidate);
        }
        (void)report(*owner, output->current);
        if (updated.accepted())
            return rgnReady;
        if (metadataFailure) {
            output->problem = static_cast<uint32_t>(*metadataFailure);
            return queryStatus(*metadataFailure);
        }
        if (updated.status == IncrementalUpdateStatus::requiresRestart)
            return rgnUnsupported;
        if (updated.status == IncrementalUpdateStatus::invalidUpdate)
            return rgnInvalid;
        return updated.problem == SearchStatus::found || updated.problem == SearchStatus::noPath
                       || updated.problem == SearchStatus::inProgress
                   ? rgnRefused
                   : queryStatus(updated.problem);
    } catch (const std::bad_alloc&) {
        owner->failure = SearchStatus::allocationFailure;
    } catch (...) {
        owner->failure = SearchStatus::callbackFailure;
    }
    // An exception after entry may leave either grant borrowed. Keep both until
    // terminal destruction, O(1) controls; never guess acceptance or retry.
    if (candidate) {
        output->work = candidate->used();
        owner->uncertainWork = std::move(candidate);
    }
    output->status = rgnIncrementalTerminal;
    output->problem = static_cast<uint32_t>(*owner->failure);
    return queryStatus(report(*owner, output->current).search.status);
}
}
extern "C" RgnStatus rgnIncrementalUpdate(RgnIncrementalQuery* owner,
                                          const RgnRevisableGraph* graph,
                                          const RgnSearchChanges* changes,
                                          const RgnIncrementalRequest* input,
                                          uint64_t work,
                                          RgnIncrementalUpdateReport* output) {
    return mutate(owner, graph, changes, input, work, output, 0);
}
extern "C" RgnStatus rgnIncrementalReanchor(RgnIncrementalQuery* owner,
                                            const RgnIncrementalRequest* input,
                                            uint64_t work,
                                            RgnIncrementalUpdateReport* output) {
    return mutate(owner, nullptr, nullptr, input, work, output, 1);
}
extern "C" RgnStatus rgnIncrementalRefresh(RgnIncrementalQuery* owner,
                                           const RgnIncrementalRequest* input,
                                           uint64_t work,
                                           RgnIncrementalUpdateReport* output) {
    return mutate(owner, nullptr, nullptr, input, work, output, 2);
}
extern "C" RgnStatus rgnIncrementalCancel(RgnIncrementalQuery* owner,
                                          RgnIncrementalReport* output) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    if (!output)
        return rgnInvalid;
    CallGuard guard;
    owner->session->cancel();
    (void)report(*owner, *output);
    return rgnReady;
}
extern "C" RgnStatus rgnIncrementalCopyPath(RgnIncrementalQuery* owner,
                                            RgnSearchPathStep* output,
                                            uint64_t capacity,
                                            uint64_t* count,
                                            RgnIncrementalReport* diagnostics) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    if (!count || !diagnostics || (!output && capacity))
        return rgnInvalid;
    *count = 0;
    CallGuard guard;
    auto current = report(*owner, *diagnostics);
    if (current.search.status != SearchStatus::found)
        return rgnAbsent;
    *count = current.search.pathSize;
    if (capacity < *count)
        return rgnRefused;
    try {
        // P path steps: O(P) time/temporary staging bounded by output bytes.
        // No caller writes before complete native copy under the episode grant.
        std::pmr::vector<SearchPathStep> path(&owner->outputMemory);
        path.resize(*count);
        auto copied = owner->session->copyPath(path);
        current = report(*owner, *diagnostics);
        if (current.search.status != SearchStatus::found)
            return queryStatus(current.search.status);
        if (copied != SearchCopyStatus::copied) {
            if (copied == SearchCopyStatus::workLimit)
                return rgnWorkLimit;
            if (copied == SearchCopyStatus::stale)
                return rgnStale;
            return rgnAbsent;
        }
        for (std::size_t i = 0; i < path.size(); ++i) {
            auto& value = path[i];
            output[i] = {value.state.value,
                         value.action ? value.action->value : 0,
                         value.cost,
                         value.action ? 1U : 0U,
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
extern "C" RgnStatus rgnIncrementalDestroy(RgnIncrementalQuery* owner) {
    if (auto code = access(owner); code != rgnReady)
        return code;
    CallGuard guard;
    delete owner;
    return rgnReady;
}
