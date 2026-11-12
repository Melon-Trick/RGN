// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "movement_catalogue.h"
#include "navigation_context.h"
#include "search_query.h"

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::search_wire;
class Source;
struct MovementScope;
thread_local MovementScope* activeMovement{};
struct MovementScope {
    SourceScope shared;
    const Source& source;
    MovementTransitionSink* sink;
    MovementScope* previous;
    MovementScope(WorkContext& context,
                  const Source& owner,
                  MovementTransitionSink* output = nullptr)
        : shared(context), source(owner), sink(output), previous(activeMovement) {
        activeMovement = this;
    }
    ~MovementScope() {
        activeMovement = previous;
    }
};
class Source final : public MovementSource {
public:
    Source(RgnMovementSourceCallbacks callbacks, MovementCatalogue catalogue)
        : callbacks_(callbacks), catalogue_(std::move(catalogue)) {}
    SourceRevision revision() const noexcept override {
        if (metadataFailure_ != SearchSourceStatus::ready)
            return {};
        try {
            const auto value = callbacks_.revision(callbacks_.user);
            if (!value.identity || !value.revision)
                metadataFailure_ = SearchSourceStatus::invalid;
            return rgn_java::revision(value);
        } catch (...) {
            metadataFailure_ = SearchSourceStatus::callbackFailure;
            return {};
        }
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        if (metadataFailure_ != SearchSourceStatus::ready)
            return metadataFailure_;
        try {
            return callbacks_.exhaustion ? sourceCode(callbacks_.exhaustion(callbacks_.user))
                                         : SearchSourceStatus::ready;
        } catch (...) {
            return SearchSourceStatus::callbackFailure;
        }
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        MovementScope scope(context, *this);
        RgnMovementNodeResult result{rgnSearchSourceInvalid, 0, {}};
        const auto status = invoke(scope, [&] {
            auto code = callbackCode(
                callbacks_.state(callbacks_.user, scope.shared.token, id.value, &result));
            if (code == SearchSourceStatus::ready)
                code = result.hasState <= 1 && (!result.hasState || valid(result.state))
                           ? sourceCode(result.status)
                           : SearchSourceStatus::invalid;
            return code;
        });
        return {status,
                status == SearchSourceStatus::ready && result.hasState
                    ? std::optional{rgn_java::state(result.state)}
                    : std::nullopt};
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        MovementScope scope(context, *this);
        RgnMovementLookup result{rgnSearchSourceInvalid, 0, {}};
        std::optional<MovementTransition> transition;
        const auto status = invoke(scope, [&] {
            auto code = callbackCode(
                callbacks_.describe(callbacks_.user, scope.shared.token, action.value, &result));
            if (code != SearchSourceStatus::ready)
                return code;
            if (result.hasTransition > 1)
                return SearchSourceStatus::invalid;
            code = sourceCode(result.status);
            if (code == SearchSourceStatus::ready && result.hasTransition) {
                transition = decode(result.transition);
                if (!transition)
                    return SearchSourceStatus::invalid;
            }
            return code;
        });
        return {status, status == SearchSourceStatus::ready ? std::move(transition) : std::nullopt};
    }
    SearchSourceStatus
    expand(SearchState state, MovementTransitionSink& sink, WorkContext& context) override {
        return enumerate(callbacks_.expand, state, sink, context);
    }
    SearchSourceStatus
    incoming(SearchState state, MovementTransitionSink& sink, WorkContext& context) override {
        return enumerate(callbacks_.incoming, state, sink, context);
    }
    SearchPresence presence(SearchState state, WorkContext& context) override {
        if (!callbacks_.presence)
            return {SearchSourceStatus::unsupported, false};
        MovementScope scope(context, *this);
        RgnSearchPresence result{rgnSearchSourceInvalid, 0};
        const auto status = invoke(scope, [&] {
            auto code = callbackCode(
                callbacks_.presence(callbacks_.user, scope.shared.token, state.value, &result));
            if (code == SearchSourceStatus::ready)
                code =
                    result.present <= 1 ? sourceCode(result.status) : SearchSourceStatus::invalid;
            return code;
        });
        return {status, status == SearchSourceStatus::ready && result.present != 0};
    }
    std::optional<MovementTransition> decode(const RgnMovementTransition& input) const noexcept {
        const auto entries = catalogue_.entries();
        if (input.model >= entries.size() || !valid(input.request.initial)
            || !valid(input.request.terminal))
            return {};
        // O(1) index lookup and shared model pin; no graph, catalogue or per-edge
        // cache allocation. All referenced model/catalogue payload and final
        // retirement costs are outside the callback's temporary-memory count.
        return MovementTransition{{input.from},
                                  {input.target},
                                  {input.action},
                                  entries[input.model]->choice().model,
                                  {rgn_java::state(input.request.initial),
                                   rgn_java::state(input.request.terminal),
                                   {input.request.body},
                                   input.request.duration}};
    }

private:
    template <class Operation>
    SearchSourceStatus invoke(MovementScope& scope, Operation operation) const {
        if (!scope.shared.token)
            return scope.shared.failure;
        // A failed metadata callback cannot turn into a coherent all-zero view
        // merely because repeated revision() calls return the same sentinel.
        // Keep the first failure; no callback retry or subsequent host read.
        if (metadataFailure_ != SearchSourceStatus::ready)
            return scope.shared.status(metadataFailure_);
        try {
            return scope.shared.status(operation());
        } catch (const std::bad_alloc&) {
            return scope.shared.status(SearchSourceStatus::allocationFailure);
        } catch (...) {
            return scope.shared.status(SearchSourceStatus::callbackFailure);
        }
    }
    SearchSourceStatus enumerate(RgnMovementSourceExpand callback,
                                 SearchState state,
                                 MovementTransitionSink& sink,
                                 WorkContext& context) {
        if (!callback)
            return SearchSourceStatus::unsupported;
        MovementScope scope(context, *this, &sink);
        uint32_t result = rgnSearchSourceInvalid;
        return invoke(scope, [&] {
            const auto code =
                callbackCode(callback(callbacks_.user, scope.shared.token, state.value, &result));
            return code == SearchSourceStatus::ready ? sourceCode(result) : code;
        });
    }
    const RgnMovementSourceCallbacks callbacks_;
    const MovementCatalogue catalogue_;
    mutable SearchSourceStatus metadataFailure_{SearchSourceStatus::ready};
};
}

extern "C" RgnStatus rgnMovementSourceEmit(uint64_t token, const RgnMovementTransition* input) {
    auto* scope = activeMovement;
    // Nested physical validation borrows its own technical context. The active
    // parent sink still refuses recursive emission before any token lookup.
    if (scope && scope->shared.token == token && scope->shared.sourceBusy) {
        scope->shared.failure = SearchSourceStatus::invalid;
        return rgnReentrant;
    }
    auto* shared = sourceScope(token);
    if (!shared || !scope || &scope->shared != shared)
        return rgnStale;
    if (shared->sourceBusy) {
        shared->failure = SearchSourceStatus::invalid;
        return rgnReentrant;
    }
    if (!input || !scope->sink || shared->stopped) {
        shared->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    if (!shared->context.work.consume(1))
        return rgnWorkLimit;
    const auto transition = scope->source.decode(*input);
    if (!transition) {
        shared->failure = SearchSourceStatus::invalid;
        return rgnInvalid;
    }
    // A downstream physical validator can call host code. It must not reenter
    // this sink while the previous emission is in progress. Nested native
    // source callbacks have their own scoped token. O(1) time/stack, no lock.
    shared->sourceBusy = true;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{shared->sourceBusy};
    try {
        if (!scope->sink->offer(*transition)) {
            shared->stopped = true;
            return rgnRefused;
        }
        return rgnReady;
    } catch (const std::bad_alloc&) {
        shared->failure = SearchSourceStatus::memoryLimit;
        return rgnMemoryLimit;
    } catch (...) {
        shared->failure = SearchSourceStatus::callbackFailure;
        return rgnCallbackFailure;
    }
}

extern "C" RgnStatus rgnNavigationContextSource(const RgnMovementSourceCallbacks* input,
                                                const RgnMovementCatalogue* catalogue,
                                                uint64_t initial,
                                                uint64_t terminal,
                                                const RgnNavigationRegistries* registries,
                                                const RgnNavigationContextLimits* limits,
                                                RgnNavigationContext** output,
                                                RgnNavigationContextReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || !limits || !input->revision || !input->state || !input->expand
        || !input->describe)
        return report->status = rgnInvalid;
    if (const auto status = access(catalogue); status != rgnReady)
        return report->status = status;
    SelectedNavigationRegistries selected;
    if (registries) {
        if (const auto status = selectNavigationRegistries(registries, selected);
            status != rgnReady)
            return report->status = status;
    }
    if (limits->inputBytes < sizeof(RgnMovementSourceCallbacks))
        return report->status = rgnMemoryLimit;
    const CallGuard guard;
    WorkBudget work(limits->work);
    try {
        // O(1) setup/retained descriptors and shared catalogue, independent of
        // its entries and source state/arc count. Capture has its own byte/work
        // quotas. Source/host/model storage, allocator/shared-control metadata
        // and callback/retirement work are separately owned, not process RSS.
        auto source = std::make_shared<Source>(*input, catalogue->value);
        NavigationBuilder builder;
        builder.source(std::move(source), {initial}, {terminal});
        report->status = captureNavigationContext(builder,
                                                  *limits,
                                                  work,
                                                  output,
                                                  *report,
                                                  sizeof(Source),
                                                  std::move(selected.search),
                                                  std::move(selected.repair));
    } catch (const std::bad_alloc&) {
        report->status = rgnAllocationFailure;
    } catch (...) {
        report->status = rgnNativeFailure;
    }
    report->work = work.used();
    return report->status;
}
