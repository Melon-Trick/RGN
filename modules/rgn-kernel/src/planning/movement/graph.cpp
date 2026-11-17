// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/movement_graph.h>
#include <cmath>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
struct Failure {
    Status status;
};
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
void accepted(Status status) {
    if (status != Status::ready)
        throw Failure{status};
}
}
MovementSearchGraph::MovementSearchGraph(std::shared_ptr<MovementSource> source,
                                         std::shared_ptr<MovementWorld> world,
                                         MovementChecks checks,
                                         SourceRevision revision,
                                         std::optional<MovementRouteSelection> route) noexcept
    : source_(std::move(source)), world_(std::move(world)), checks_(checks), identity_(revision),
      sourceRevision_{}, worldRevision_{}, route_(std::move(route)) {
    if (!source_ || !world_ || !std::isfinite(checks.positionTolerance)
        || checks.positionTolerance < 0 || !std::isfinite(checks.velocityTolerance)
        || checks.velocityTolerance < 0) {
        fault_ = Status::invalid;
        return;
    }
    sourceRevision_ = source_->revision();
    worldRevision_ = world_->revision();
}
bool MovementSearchGraph::current() const noexcept {
    return source_ && world_ && source_->revision() == sourceRevision_
           && world_->revision() == worldRevision_;
}
SourceRevision MovementSearchGraph::revision() const noexcept {
    return fault_ == Status::ready && current()
               ? identity_
               : SourceRevision{identity_.identity, identity_.revision ^ 1};
}
SearchSourceStatus MovementSearchGraph::health(const WorkContext& context) const noexcept {
    if (fault_ != Status::ready)
        return fault_;
    if (context.work.exhausted())
        return Status::workLimit;
    return current() ? Status::ready : Status::stale;
}
template <class F>
SearchSourceStatus MovementSearchGraph::run(WorkContext& context, F&& operation) const {
    if (busy_) {
        fault_ = Status::invalid;
        return fault_;
    }
    busy_ = true;
    Leave leave{busy_};
    auto status = Status::ready;
    try {
        accepted(health(context));
        if (!context.work.consume(1))
            throw Failure{Status::workLimit};
        operation();
    } catch (Failure failure) {
        status = failure.status;
    } catch (const std::bad_alloc&) {
        status = Status::allocationFailure;
    } catch (...) {
        status = Status::callbackFailure;
    }
    const auto after = health(context);
    return after == Status::ready ? status : after;
}
SearchPresence MovementSearchGraph::presence(SearchState state, WorkContext& context) const {
    bool present{};
    const auto status = run(context, [&] {
        const auto result = source_->presence(state, context);
        accepted(result.status);
        present = result.present;
    });
    return {status, status == Status::ready && present};
}
SearchSourceStatus MovementSearchGraph::arcs(SearchState state,
                                             SearchAdjacency direction,
                                             SearchArcSink& sink,
                                             WorkContext& context) const {
    return run(context, [&] {
        if (direction != SearchAdjacency::outgoing && direction != SearchAdjacency::incoming)
            throw Failure{Status::invalid};
        const auto found = source_->presence(state, context);
        accepted(found.status);
        if (!found.present)
            return;
        // O(1) view/control storage, no allocation or retained query state. The
        // source's incident enumeration, physical validation/sink/scratch and
        // allocator costs are ADDITIONAL, not constant-time graph operations.
        MovementSearchSpace physical(*source_, *world_, {0}, checks_, identity_, route_);
        accepted(physical.arcs(state, direction, sink, context));
    });
}
SearchBound MovementSearchGraph::estimate(SearchState, SearchState, WorkContext& context) const {
    return {run(context, [] {}), 0};
}
SearchSourceStatus MovementSearchGraph::exhaustionStatus() const noexcept {
    if (busy_) {
        fault_ = Status::invalid;
        return fault_;
    }
    busy_ = true;
    Leave leave{busy_};
    if (fault_ != Status::ready)
        return fault_;
    if (!current())
        return Status::stale;
    const auto status = source_->exhaustionStatus();
    if (fault_ != Status::ready)
        return fault_;
    return current() ? status : Status::stale;
}
MovementLookup MovementSearchGraph::describe(SearchAction action, WorkContext& context) const {
    std::optional<MovementTransition> proposal;
    const auto status = run(context, [&] {
        MovementSearchSpace physical(*source_, *world_, {0}, checks_, identity_);
        auto result = physical.describe(action, context);
        accepted(result.status);
        proposal = std::move(result.transition);
    });
    return {status, status == Status::ready ? proposal : std::nullopt};
}
} // namespace rgn
