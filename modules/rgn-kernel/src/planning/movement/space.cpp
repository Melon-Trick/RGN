// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/movement_search.h>
#include <cmath>
#include <limits>
#include <utility>

namespace rgn {
namespace {
SearchSourceStatus statusOf(MovementStatus status) {
    switch (status) {
        case MovementStatus::ready:
            return SearchSourceStatus::ready;
        case MovementStatus::unsupported:
            return SearchSourceStatus::unsupported;
        case MovementStatus::workLimit:
            return SearchSourceStatus::workLimit;
        case MovementStatus::memoryLimit:
            return SearchSourceStatus::memoryLimit;
        case MovementStatus::stale:
            return SearchSourceStatus::stale;
        case MovementStatus::allocationFailure:
            return SearchSourceStatus::allocationFailure;
        case MovementStatus::callbackFailure:
            return SearchSourceStatus::callbackFailure;
        case MovementStatus::numericRange:
            return SearchSourceStatus::numericRange;
        case MovementStatus::missingData:
            return SearchSourceStatus::missingData;
        case MovementStatus::phaseLimit:
            return SearchSourceStatus::stateLimit;
        default:
            return SearchSourceStatus::invalid;
    }
}
bool finite(const MovementState& s) {
    return s.position.finite() && s.velocity.finite();
}
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
class ValidatingSink final : public MovementTransitionSink {
public:
    ValidatingSink(SearchState state,
                   MovementState canonical,
                   SearchAdjacency direction,
                   MovementLinkSink& sink,
                   MovementWorld& world,
                   MovementChecks checks,
                   WorkContext& context,
                   MovementSearchStatistics& statistics)
        : state_(state), canonical_(canonical), direction_(direction), sink_(sink), world_(world),
          checks_(checks), context_(context), stats_(statistics) {}
    bool offer(const MovementTransition& transition) override {
        if (stopped_)
            return false;
        if (!context_.work.consume(1))
            return fail(SearchSourceStatus::workLimit);
        if (stats_.proposed == std::numeric_limits<std::uint64_t>::max())
            return fail(SearchSourceStatus::numericRange);
        ++stats_.proposed;
        if (!transition.model
            || (direction_ == SearchAdjacency::outgoing
                    ? transition.from != state_ || transition.request.initial != canonical_
                    : transition.target != state_ || transition.request.terminal != canonical_))
            return fail(SearchSourceStatus::invalid);
        const auto prepared = prepareMovement(
            *transition.model, transition.request, world_, checks_, context_.work, context_.memory);
        if (prepared.status == MovementStatus::refused) {
            ++stats_.refused;
            stats_.lastRefusal = prepared.refusal;
        } else if (prepared.status != MovementStatus::ready) {
            stats_.lastRefusal = prepared.refusal;
            return fail(statusOf(prepared.status));
        }
        if (!sink_.offer(transition, prepared)) {
            stopped_ = true;
            return false;
        }
        if (prepared.status == MovementStatus::ready)
            ++stats_.accepted;
        return true;
    }
    SearchSourceStatus status() const noexcept {
        return status_;
    }
    bool stopped() const noexcept {
        return stopped_;
    }

private:
    bool fail(SearchSourceStatus status) {
        status_ = status;
        stopped_ = true;
        return false;
    }
    SearchState state_;
    MovementState canonical_;
    SearchAdjacency direction_;
    MovementLinkSink& sink_;
    MovementWorld& world_;
    MovementChecks checks_;
    WorkContext& context_;
    MovementSearchStatistics& stats_;
    SearchSourceStatus status_{SearchSourceStatus::ready};
    bool stopped_{};
};
}
MovementSearchSpace::MovementSearchSpace(MovementSource& source,
                                         MovementWorld& world,
                                         SearchState goal,
                                         MovementChecks checks,
                                         SourceRevision revision,
                                         std::optional<MovementRouteSelection> route) noexcept
    : source_(source), world_(world), goal_(goal), checks_(checks),
      sourceRevision_(source.revision()), worldRevision_(world.revision()),
      attemptRevision_(revision), route_(std::move(route)) {}
bool MovementSearchSpace::current() const noexcept {
    return source_.revision() == sourceRevision_ && world_.revision() == worldRevision_;
}
SourceRevision MovementSearchSpace::revision() const noexcept {
    // Invalid-view sentinel, not a hash of independent source revisions. A new
    // adapter is required after changes. Even a query born on this sentinel
    // receives explicit stale from evaluate/expand instead of accepting it.
    return current() && fault_ == SearchSourceStatus::ready
               ? attemptRevision_
               : SourceRevision{attemptRevision_.identity, attemptRevision_.revision ^ 1};
}
SearchSourceStatus MovementSearchSpace::health(const WorkContext& context) const noexcept {
    if (context.work.exhausted())
        return SearchSourceStatus::workLimit;
    if (!current())
        return SearchSourceStatus::stale;
    return fault_;
}
SearchSourceStatus MovementSearchSpace::exhaustionStatus() const noexcept {
    if (busy_) {
        fault_ = SearchSourceStatus::invalid;
        return fault_;
    }
    busy_ = true;
    Leave leave{busy_};
    if (!current())
        return SearchSourceStatus::stale;
    if (fault_ != SearchSourceStatus::ready)
        return fault_;
    // O(1) adapter time/space, no allocation/cache; source metadata must also
    // be O(1). A* owns the one terminal credit and checks work after this call.
    // Recheck revision/reentrancy even when the callback returns ready.
    const auto status = source_.exhaustionStatus();
    if (!current())
        return SearchSourceStatus::stale;
    return fault_ == SearchSourceStatus::ready ? status : fault_;
}
SearchEvaluation MovementSearchSpace::evaluate(SearchState state, WorkContext& context) {
    if (busy_) {
        fault_ = SearchSourceStatus::invalid;
        return {fault_, false, 0};
    }
    busy_ = true;
    Leave leave{busy_};
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status, false, 0};
    if (!std::isfinite(checks_.positionTolerance) || checks_.positionTolerance < 0
        || !std::isfinite(checks_.velocityTolerance) || checks_.velocityTolerance < 0)
        return {SearchSourceStatus::invalid, false, 0};
    if (!context.work.consume(1))
        return {SearchSourceStatus::workLimit, false, 0};
    const auto node = source_.state(state, context);
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status, false, 0};
    if (node.status != SearchSourceStatus::ready)
        return {node.status, false, 0};
    if (!node.state || !finite(*node.state))
        return {SearchSourceStatus::invalid, false, 0};
    if (state != goal_) {
        const auto goal = source_.state(goal_, context);
        if (const auto status = health(context); status != SearchSourceStatus::ready)
            return {status, false, 0};
        if (goal.status != SearchSourceStatus::ready)
            return {goal.status, false, 0};
        if (!goal.state || !finite(*goal.state))
            return {SearchSourceStatus::invalid, false, 0};
    }
    return {SearchSourceStatus::ready, state == goal_, 0};
}
SearchSourceStatus
MovementSearchSpace::expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) {
    struct Forward final : SearchArcSink {
        SearchTransitionSink& sink;
        explicit Forward(SearchTransitionSink& sink) : sink(sink) {}
        bool offer(const SearchArc& edge) override {
            return sink.offer({edge.target, edge.action, edge.cost, edge.priority});
        }
    } forward{sink};
    return arcs(state, SearchAdjacency::outgoing, forward, context);
}
SearchSourceStatus MovementSearchSpace::arcs(SearchState state,
                                             SearchAdjacency direction,
                                             SearchArcSink& sink,
                                             WorkContext& context) {
    struct Arcs final : MovementLinkSink {
        SearchArcSink& sink;
        MovementWorld& world;
        WorkContext& context;
        const std::optional<MovementRouteSelection>& route;
        SearchSourceStatus status{SearchSourceStatus::ready};
        Arcs(SearchArcSink& output,
             MovementWorld& physical,
             WorkContext& work,
             const std::optional<MovementRouteSelection>& mode)
            : sink(output), world(physical), context(work), route(mode) {}
        bool offer(const MovementTransition& transition,
                   const MovementPreparation& prepared) override {
            if (prepared.status == MovementStatus::refused)
                return true;
            const auto& candidate = *prepared.candidate;
            auto cost = candidate.program().cost;
            if (route) {
                const auto score =
                    movementRouteCost(*route, candidate, *transition.model, world, context);
                status = score.status;
                if (status != SearchSourceStatus::ready)
                    return false;
                cost = score.value;
            }
            return sink.offer({transition.from,
                               transition.target,
                               transition.action,
                               cost,
                               candidate.program().priority});
        }
    } arcs{sink, world_, context, route_};
    const auto visited = inspect(state, direction, arcs, context);
    // The downstream search sink owns its refusal.
    return visited.stopped ? (arcs.status == SearchSourceStatus::ready ? SearchSourceStatus::invalid
                                                                       : arcs.status)
                           : visited.status;
}

MovementLinkVisit MovementSearchSpace::inspectLinks(SearchState state,
                                                    MovementLinkSink& sink,
                                                    WorkContext& context) noexcept try {
    auto visited = inspect(state, SearchAdjacency::outgoing, sink, context);
    // Sources use invalid to report a downstream sink stop. The public
    // visitor can distinguish its own deliberate stop from an invalid offer.
    if (visited.stopped && visited.status == SearchSourceStatus::invalid)
        visited.status = SearchSourceStatus::ready;
    return visited;
} catch (const std::bad_alloc&) {
    const auto status = health(context);
    return {status == SearchSourceStatus::ready ? SearchSourceStatus::allocationFailure : status};
} catch (...) {
    const auto status = health(context);
    return {status == SearchSourceStatus::ready ? SearchSourceStatus::callbackFailure : status};
}

MovementLinkVisit MovementSearchSpace::inspect(SearchState state,
                                               SearchAdjacency direction,
                                               MovementLinkSink& sink,
                                               WorkContext& context) {
    if (busy_) {
        fault_ = SearchSourceStatus::invalid;
        return {fault_};
    }
    busy_ = true;
    Leave leave{busy_};
    if (direction != SearchAdjacency::outgoing && direction != SearchAdjacency::incoming)
        return {SearchSourceStatus::invalid};
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status};
    if (!context.work.consume(1))
        return {SearchSourceStatus::workLimit};
    const auto node = source_.state(state, context);
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status};
    if (node.status != SearchSourceStatus::ready)
        return {node.status};
    if (!node.state || !finite(*node.state))
        return {SearchSourceStatus::invalid};
    ValidatingSink validated(
        state, *node.state, direction, sink, world_, checks_, context, statistics_);
    const auto status = direction == SearchAdjacency::outgoing
                            ? source_.expand(state, validated, context)
                            : source_.incoming(state, validated, context);
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status};
    if (validated.status() != SearchSourceStatus::ready)
        return {validated.status()};
    return {status, validated.stopped()};
}
MovementLookup MovementSearchSpace::describe(SearchAction action, WorkContext& context) try {
    if (busy_) {
        fault_ = SearchSourceStatus::invalid;
        return {fault_, {}};
    }
    busy_ = true;
    Leave leave{busy_};
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status, {}};
    if (!context.work.consume(1))
        return {SearchSourceStatus::workLimit, {}};
    auto result = source_.describe(action, context);
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status, {}};
    if (result.status != SearchSourceStatus::ready) {
        result.transition.reset();
        return result;
    }
    if (!result.transition || result.transition->action != action || !result.transition->model)
        return {SearchSourceStatus::invalid, {}};
    const auto from = source_.state(result.transition->from, context);
    const auto target = source_.state(result.transition->target, context);
    if (const auto status = health(context); status != SearchSourceStatus::ready)
        return {status, {}};
    if (from.status != SearchSourceStatus::ready)
        return {from.status, {}};
    if (target.status != SearchSourceStatus::ready)
        return {target.status, {}};
    if (!from.state || !target.state || *from.state != result.transition->request.initial
        || *target.state != result.transition->request.terminal)
        return {SearchSourceStatus::invalid, {}};
    return result;
} catch (const std::bad_alloc&) {
    const auto status = health(context);
    return {status == SearchSourceStatus::ready ? SearchSourceStatus::allocationFailure : status,
            {}};
} catch (...) {
    const auto status = health(context);
    return {status == SearchSourceStatus::ready ? SearchSourceStatus::callbackFailure : status, {}};
}
} // namespace rgn
