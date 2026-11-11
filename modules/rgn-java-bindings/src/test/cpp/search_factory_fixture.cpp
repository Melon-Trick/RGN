// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "search_factory_fixture.h"
#include <rgn/planning/search_registry.h>
#include <memory>
#include <memory_resource>
#include <new>
#include <stdexcept>
#include <vector>

struct RgnTestSearchFactory {
    RgnSearchRegistry* registry{};
    RgnTestSearchCounts counts{};
};
namespace {
using namespace rgn;
SearchSourceStatus status(RgnStatus code) noexcept {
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
        case rgnCallbackFailure:
            return SearchSourceStatus::callbackFailure;
        case rgnAllocationFailure:
            return SearchSourceStatus::allocationFailure;
        case rgnNumericRange:
            return SearchSourceStatus::numericRange;
        default:
            return SearchSourceStatus::invalid;
    }
}
struct Call {
    uint64_t token;
    SourceRevision revision;
    SearchTransitionSink* sink{};
};
class Workspace final : public std::pmr::memory_resource {
public:
    explicit Workspace(Call& call) : call_(call) {}

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        void* output{};
        if (rgnSearchWorkspaceAllocate(call_.token, bytes, alignment, &output) != rgnReady)
            throw std::bad_alloc();
        return output;
    }
    // The production query owns this monotone workspace and its original quota.
    void do_deallocate(void*, std::size_t, std::size_t) override {}
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    Call& call_;
};
class Space final : public SearchSpace {
public:
    explicit Space(Call& call) : call_(call) {}
    SourceRevision revision() const noexcept override {
        return call_.revision;
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        RgnSearchEvaluation output{};
        const auto code = rgnSearchSourceEvaluate(call_.token, state.value, &output);
        return {status(code), output.goal != 0, output.heuristic};
    }
    SearchSourceStatus
    expand(SearchState state, SearchTransitionSink& sink, WorkContext&) override {
        call_.sink = &sink;
        uint32_t output{};
        const auto code = rgnSearchSourceExpand(
            call_.token,
            state.value,
            [](void* user, uint64_t token, const RgnSearchTransition* edge) {
                auto& call = *static_cast<Call*>(user);
                const auto previous = call.token;
                call.token = token;
                try {
                    const auto accepted = call.sink->offer(
                        {{edge->target}, {edge->action}, edge->cost, edge->priority});
                    call.token = previous;
                    return RgnStatus{accepted ? rgnReady : rgnRefused};
                } catch (...) {
                    call.token = previous;
                    throw;
                }
            },
            &call_,
            &output);
        call_.sink = nullptr;
        return status(code);
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        uint32_t output{};
        return status(rgnSearchSourceExhaustion(call_.token, &output));
    }

private:
    Call& call_;
};
struct Query {
    RgnTestSearchFactory& factory;
    Call call;
    Workspace memory;
    Space source;
    WorkBudget localWork;
    std::unique_ptr<SearchQuery> query;
    Query(RgnTestSearchFactory& owner,
          uint64_t token,
          RgnSearchFactoryInput input,
          uint64_t remaining)
        : factory(owner), call{token, {input.revision.identity, input.revision.revision}},
          memory(call), source(call), localWork(remaining) {}
};
RgnSearchReport report(const SearchReport& value) noexcept {
    return {{value.revision.identity, value.revision.revision},
            static_cast<uint32_t>(value.status),
            0,
            value.pathSize,
            value.cost,
            {0,
             0,
             0,
             0,
             value.statistics.staleEntries,
             value.statistics.states,
             value.statistics.queued}};
}
}
extern "C" RgnTestSearchFactory* rgnTestSearchCreate() {
    auto result = std::make_unique<RgnTestSearchFactory>();
    const RgnSearchRegistryInput input{1, 128, 4096};
    RgnSearchRegistryReport output{};
    if (rgnSearchRegistryCreate(&input, &result->registry, &output) != rgnReady)
        throw std::runtime_error("fixture registry create");
    const RgnSearchAlgorithmDefinition definition{
        result.get(),
        [](void* user,
           uint64_t token,
           const RgnSearchFactoryInput* input,
           void** output,
           RgnSearchReport* snapshot) {
            auto& factory = *static_cast<RgnTestSearchFactory*>(user);
            ++factory.counts.created;
            uint64_t remaining{};
            const auto code = rgnSearchRemaining(token, &remaining);
            if (code != rgnReady)
                return code;
            void* storage{};
            const auto allocated =
                rgnSearchWorkspaceAllocate(token, sizeof(Query), alignof(Query), &storage);
            if (allocated != rgnReady)
                return allocated;
            auto* state =
                std::construct_at(static_cast<Query*>(storage), factory, token, *input, remaining);
            *output = state;
            const SearchRegistry integrated;
            auto made = integrated.create(searchAlgorithms::aStar,
                                          state->source,
                                          {input->initial},
                                          state->localWork,
                                          {input->limits.maximumStates,
                                           input->limits.maximumQueuedEntries,
                                           input->limits.maximumBytes},
                                          state->memory);
            if (!made.query)
                return RgnStatus{rgnCallbackFailure};
            state->query = std::move(made.query);
            *snapshot = report(state->query->report());
            return RgnStatus{rgnReady};
        },
        [](void* user, uint64_t token, uint64_t steps, RgnSearchReport* output) {
            auto& state = *static_cast<Query*>(user);
            ++state.factory.counts.advanced;
            state.call.token = token;
            const auto before = state.localWork.used();
            const auto value = state.query->advance(steps);
            // A local ledger bounds the delegated native solver; every actual
            // delta is charged to the ORIGINAL production grant before publish.
            // Source/view work is already charged by its native service. No reset.
            const auto code = rgnSearchConsume(token, state.localWork.used() - before);
            *output = report(value);
            return code;
        },
        [](void* user, uint64_t token, RgnSearchPathStep* output, uint64_t count) {
            auto& state = *static_cast<Query*>(user);
            ++state.factory.counts.copied;
            state.call.token = token;
            std::pmr::vector<SearchPathStep> path(&state.memory);
            path.resize(count);
            const auto before = state.localWork.used();
            const auto copied = state.query->copyPath(path);
            const auto code = rgnSearchConsume(token, state.localWork.used() - before);
            if (code != rgnReady)
                return code;
            if (copied != SearchCopyStatus::copied)
                return RgnStatus{copied == SearchCopyStatus::workLimit ? rgnWorkLimit : rgnStale};
            for (std::size_t i = 0; i < path.size(); ++i)
                output[i] = {path[i].state.value,
                             path[i].action ? path[i].action->value : 0,
                             path[i].cost,
                             path[i].action ? 1U : 0U,
                             0};
            return RgnStatus{rgnReady};
        },
        [](void* user) {
            static_cast<Query*>(user)->query->cancel();
            return RgnStatus{rgnReady};
        },
        [](void* user) {
            auto* state = static_cast<Query*>(user);
            ++state->factory.counts.destroyed;
            std::destroy_at(state);
        }};
    if (rgnSearchRegistryAdd(result->registry, {"test.native", 11}, &definition, &output)
        != rgnReady)
        throw std::runtime_error("fixture registration");
    return result.release();
}
extern "C" RgnSearchRegistry* rgnTestSearchRegistry(RgnTestSearchFactory* factory) {
    return factory->registry;
}
extern "C" RgnTestSearchCounts rgnTestSearchCounts(const RgnTestSearchFactory* factory) {
    return factory->counts;
}
extern "C" RgnStatus rgnTestSearchDestroy(RgnTestSearchFactory* factory) {
    const auto code = rgnSearchRegistryDestroy(factory->registry);
    if (code == rgnReady)
        delete factory;
    return code;
}
