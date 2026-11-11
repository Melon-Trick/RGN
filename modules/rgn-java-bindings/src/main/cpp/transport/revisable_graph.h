// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "search_query.h"
#include <optional>

namespace rgn_java::search_wire {
// Synchronous C callback adapter shared by incremental search and table builds.
// Owns metadata only; callers own callbacks/user through their operation/session.
class CallbackGraph final : public rgn::RevisableSearchGraph {
public:
    explicit CallbackGraph(RgnRevisableGraph callbacks) : callbacks_(callbacks) {}
    rgn::SourceRevision revision() const noexcept override {
        try {
            auto value = callbacks_.revision(callbacks_.user);
            if (!value.identity || !value.revision)
                failure_ = rgn::SearchStatus::invalidSource;
            return {value.identity, value.revision};
        } catch (...) {
            failure_ = rgn::SearchStatus::callbackFailure;
            return {};
        }
    }
    rgn::SearchSourceStatus exhaustionStatus() const noexcept override {
        try {
            return sourceCode(callbacks_.exhaustion(callbacks_.user));
        } catch (...) {
            failure_ = rgn::SearchStatus::callbackFailure;
            return rgn::SearchSourceStatus::callbackFailure;
        }
    }
    rgn::SearchPresence presence(rgn::SearchState state, rgn::WorkContext& context) const override {
        SourceScope scope(context);
        if (!scope.token)
            return {scope.failure, false};
        RgnSearchPresence result{rgnSearchSourceInvalid, 0};
        try {
            auto code = callbackCode(
                callbacks_.presence(callbacks_.user, scope.token, state.value, &result));
            if (code == rgn::SearchSourceStatus::ready)
                code = result.present <= 1 ? sourceCode(result.status)
                                           : rgn::SearchSourceStatus::invalid;
            return {scope.status(code), result.present != 0};
        } catch (const std::bad_alloc&) {
            return {rgn::SearchSourceStatus::allocationFailure, false};
        } catch (...) {
            return {rgn::SearchSourceStatus::callbackFailure, false};
        }
    }
    rgn::SearchSourceStatus arcs(rgn::SearchState state,
                                 rgn::SearchAdjacency adjacency,
                                 rgn::SearchArcSink& sink,
                                 rgn::WorkContext& context) const override {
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
                adjacency == rgn::SearchAdjacency::outgoing ? rgnSearchOutgoing : rgnSearchIncoming,
                &result));
            return scope.status(code == rgn::SearchSourceStatus::ready ? sourceCode(result) : code);
        } catch (const std::bad_alloc&) {
            return rgn::SearchSourceStatus::allocationFailure;
        } catch (...) {
            return rgn::SearchSourceStatus::callbackFailure;
        }
    }
    rgn::SearchBound
    estimate(rgn::SearchState from, rgn::SearchState to, rgn::WorkContext& context) const override {
        SourceScope scope(context);
        if (!scope.token)
            return {scope.failure, 0};
        RgnSearchBound result{rgnSearchSourceInvalid, 0, 0};
        try {
            auto code = callbackCode(
                callbacks_.estimate(callbacks_.user, scope.token, from.value, to.value, &result));
            if (code == rgn::SearchSourceStatus::ready)
                code =
                    !result.reserved ? sourceCode(result.status) : rgn::SearchSourceStatus::invalid;
            return {scope.status(code), result.value};
        } catch (const std::bad_alloc&) {
            return {rgn::SearchSourceStatus::allocationFailure, 0};
        } catch (...) {
            return {rgn::SearchSourceStatus::callbackFailure, 0};
        }
    }
    std::optional<rgn::SearchStatus> failure() const noexcept {
        return failure_;
    }

private:
    RgnRevisableGraph callbacks_;
    mutable std::optional<rgn::SearchStatus> failure_;
};
inline bool validGraph(const RgnRevisableGraph& graph) noexcept {
    return graph.revision && graph.presence && graph.arcs && graph.estimate && graph.exhaustion;
}
}
