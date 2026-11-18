// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/joined_movement.h>
#include "detail/source_frame.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <utility>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
constexpr auto idBits = std::numeric_limits<std::uint64_t>::digits - 2;
constexpr auto idLimit = std::uint64_t{1} << idBits;
constexpr auto linkTag = std::uint64_t{2};

std::uint64_t tag(std::uint64_t id) noexcept {
    return id >> idBits;
}

std::uint64_t local(std::uint64_t id) noexcept {
    return id & (idLimit - 1);
}

std::uint64_t encode(std::uint64_t slot, std::uint64_t id) noexcept {
    return (slot << idBits) | id;
}

}
bool movement_detail::validSourceFrame(Vec3 translation,
                                       const RigidRotation& rotation,
                                       std::optional<double> maximumPositionError,
                                       std::optional<double> maximumVelocityError) noexcept {
    const auto validLimit = [](std::optional<double> limit) {
        return !limit || (std::isfinite(*limit) && *limit >= 0);
    };
    return translation.finite() && validLimit(maximumPositionError)
           && validLimit(maximumVelocityError)
           && (rotation.isCardinal() || (maximumPositionError && maximumVelocityError));
}
namespace {
bool validFrame(const MovementSourceView& view) noexcept {
    return movement_detail::validSourceFrame(view.translation,
                                             view.rotation,
                                             view.maximumRoundTripError,
                                             view.maximumVelocityRoundTripError);
}
bool withinError(Vec3 error, double limit) noexcept {
    return error.finite()
           && std::max({std::abs(error.x), std::abs(error.y), std::abs(error.z)}) <= limit;
}

}
SearchSourceStatus
movement_detail::toCommonFrame(MovementState& state,
                               Vec3 translation,
                               const RigidRotation& rotation,
                               std::optional<double> maximumPositionError,
                               std::optional<double> maximumVelocityError) noexcept {
    const auto point = rotation.rotate(state.position);
    const auto position = point + translation;
    const auto velocity = rotation.rotate(state.velocity);
    if (!position.finite() || !velocity.finite())
        return Status::numericRange;
    if (rotation.isCardinal()) {
        // The exact signed permutation preserves the maximum component
        // error. Work and scratch are O(1), excluding child/model callbacks.
        if (maximumPositionError
            && !withinError((position - translation) - point, *maximumPositionError))
            return Status::numericRange;
    } else {
        const auto positionError = rotation.unrotate(position - translation) - state.position;
        const auto velocityError = rotation.unrotate(velocity) - state.velocity;
        if (!withinError(positionError, *maximumPositionError)
            || !withinError(velocityError, *maximumVelocityError))
            return Status::numericRange;
    }
    state.position = position;
    state.velocity = velocity;
    return Status::ready;
}
namespace {
Status remap(MovementTransition& transition,
             std::uint64_t slot,
             const MovementSourceView& view,
             MovementBody body) noexcept {
    if (transition.request.body.value != body.value)
        return Status::invalid;
    if (transition.from.value >= idLimit || transition.target.value >= idLimit
        || transition.action.value >= idLimit)
        return Status::numericRange;
    transition.from.value = encode(slot, transition.from.value);
    transition.target.value = encode(slot, transition.target.value);
    transition.action.value = encode(slot, transition.action.value);
    if (const auto status = movement_detail::toCommonFrame(transition.request.initial, view);
        status != Status::ready)
        return status;
    return movement_detail::toCommonFrame(transition.request.terminal, view);
}

class RemappingSink final : public MovementTransitionSink {
public:
    RemappingSink(MovementTransitionSink& sink,
                  std::uint64_t slot,
                  const MovementSourceView& view,
                  MovementBody body,
                  WorkContext& context) noexcept
        : sink_(sink), slot_(slot), view_(view), body_(body), context_(context) {}

    bool offer(const MovementTransition& proposal) override {
        if (status_ != Status::ready)
            return false;
        if (!context_.work.consume(1)) {
            status_ = Status::workLimit;
            return false;
        }
        auto transition = proposal;
        status_ = remap(transition, slot_, view_, body_);
        if (status_ != Status::ready)
            return false;
        if (!sink_.offer(transition))
            status_ = Status::invalid;
        return status_ == Status::ready;
    }

    Status status() const noexcept {
        return status_;
    }

private:
    MovementTransitionSink& sink_;
    std::uint64_t slot_;
    const MovementSourceView& view_;
    MovementBody body_;
    WorkContext& context_;
    Status status_{Status::ready};
};
} // namespace

JoinedMovementSource::JoinedMovementSource(MovementSourceView first,
                                           std::optional<MovementSourceView> second,
                                           std::span<const MovementSourceLink> links,
                                           MovementBody body,
                                           SourceRevision revision) noexcept
    : views_{first, second}, childRevisions_{first.source.revision(),
                                             second ? second->source.revision() : SourceRevision{}},
      links_(links), body_(body), revision_(revision) {}

std::optional<SearchState> JoinedMovementSource::stateId(MovementSourceSlot slot,
                                                         SearchState id) noexcept {
    if (id.value >= idLimit)
        return std::nullopt;
    switch (slot) {
        case MovementSourceSlot::first:
            return id;
        case MovementSourceSlot::second:
            return SearchState{encode(1, id.value)};
    }
    return std::nullopt;
}

JoinedMovementBuild JoinedMovementSource::build(MovementSourceView view,
                                                MovementBody body,
                                                SourceRevision revision,
                                                WorkContext& context) {
    if (!context.work.consume(1))
        return {Status::workLimit, {}};
    if (!validFrame(view))
        return {Status::invalid, {}};
    return {Status::ready, JoinedMovementSource(view, {}, {}, body, revision)};
}

JoinedMovementBuild JoinedMovementSource::build(MovementSourceView first,
                                                MovementSourceView second,
                                                std::span<const MovementSourceLink> links,
                                                MovementBody body,
                                                SourceRevision revision,
                                                WorkContext& context) {
    if (!context.work.consume(1))
        return {Status::workLimit, {}};
    if (!validFrame(first) || !validFrame(second))
        return {Status::invalid, {}};
    if (links.size() > idLimit)
        return {Status::numericRange, {}};
    // L links: O(L) structural validation, O(1) retained and scratch space.
    // Ownership, ordering and capacity of the immutable table belong to its host.
    SearchState previous{};
    for (const auto& link : links) {
        if (!context.work.consume(1))
            return {Status::workLimit, {}};
        if (tag(link.from.value) >= linkTag || tag(link.target.value) >= linkTag
            || tag(link.from.value) == tag(link.target.value) || link.from.value < previous.value
            || !link.model || !std::isfinite(link.duration) || link.duration <= 0)
            return {Status::invalid, {}};
        previous = link.from;
    }
    return {Status::ready, JoinedMovementSource(first, second, links, body, revision)};
}

JoinedMovementBuild JoinedMovementSource::buildRevisable(MovementSourceView first,
                                                         MovementSourceView second,
                                                         std::span<const MovementSourceLink> links,
                                                         std::span<const std::size_t> incomingLinks,
                                                         MovementBody body,
                                                         SourceRevision revision,
                                                         WorkContext& context) {
    if (incomingLinks.size() != links.size())
        return {Status::invalid, {}};
    auto built = build(first, second, links, body, revision, context);
    if (!built.source)
        return built;
    // L links: O(L) work and O(1) scratch. Strict (target, ordinal) order
    // rules out repeats. L unique in-range entries prove complete coverage.
    // The host's immutable O(L) directory is shared, with no copy in the join.
    std::optional<std::pair<std::uint64_t, std::size_t>> previous;
    for (const auto index : incomingLinks) {
        if (!context.work.consume(1))
            return {Status::workLimit, {}};
        if (index >= links.size())
            return {Status::invalid, {}};
        const auto key = std::pair{links[index].target.value, index};
        if (previous && key <= *previous)
            return {Status::invalid, {}};
        previous = key;
    }
    built.source->incomingLinks_ = incomingLinks;
    return built;
}

bool JoinedMovementSource::current() const noexcept {
    return views_[0]->source.revision() == childRevisions_[0]
           && (!views_[1] || views_[1]->source.revision() == childRevisions_[1]);
}

SourceRevision JoinedMovementSource::revision() const noexcept {
    return current() ? revision_ : SourceRevision{revision_.identity, revision_.revision ^ 1};
}

Status JoinedMovementSource::health(const WorkContext& context) const noexcept {
    if (context.work.exhausted())
        return Status::workLimit;
    return current() ? Status::ready : Status::stale;
}

Status JoinedMovementSource::exhaustionStatus() const noexcept {
    if (!current())
        return Status::stale;
    for (const auto& view : views_) {
        if (!view)
            break;
        const auto status = view->source.exhaustionStatus();
        if (!current())
            return Status::stale;
        if (status != Status::ready)
            return status;
    }
    return Status::ready;
}

MovementNodeResult JoinedMovementSource::state(SearchState id, WorkContext& context) {
    if (const auto status = health(context); status != Status::ready)
        return {status, {}};
    const auto slot = tag(id.value);
    if (slot >= views_.size() || !views_[slot])
        return {Status::invalid, {}};
    if (!context.work.consume(1))
        return {Status::workLimit, {}};
    const auto& view = *views_[slot];
    auto node = view.source.state({local(id.value)}, context);
    if (const auto status = health(context); status != Status::ready)
        return {status, {}};
    if (node.status != Status::ready)
        return {node.status, {}};
    if (!node.state)
        return {Status::invalid, {}};
    if (const auto status = movement_detail::toCommonFrame(*node.state, view);
        status != Status::ready)
        return {status, {}};
    return node;
}

Status
JoinedMovementSource::expand(SearchState id, MovementTransitionSink& sink, WorkContext& context) {
    return incident(id, SearchAdjacency::outgoing, sink, context);
}

SearchPresence JoinedMovementSource::presence(SearchState id, WorkContext& context) {
    if (const auto status = health(context); status != Status::ready)
        return {status, false};
    if (!context.work.consume(1))
        return {Status::workLimit, false};
    const auto slot = tag(id.value);
    if (slot >= views_.size() || !views_[slot])
        return {Status::ready, false};
    const auto result = views_[slot]->source.presence({local(id.value)}, context);
    const auto status = health(context);
    return status == Status::ready ? result : SearchPresence{status, false};
}

Status
JoinedMovementSource::incoming(SearchState id, MovementTransitionSink& sink, WorkContext& context) {
    return incident(id, SearchAdjacency::incoming, sink, context);
}

Status JoinedMovementSource::incident(SearchState id,
                                      SearchAdjacency adjacency,
                                      MovementTransitionSink& sink,
                                      WorkContext& context) {
    if (const auto status = health(context); status != Status::ready)
        return status;
    const auto slot = tag(id.value);
    if (slot >= views_.size() || !views_[slot])
        return Status::invalid;
    const bool reverse = adjacency == SearchAdjacency::incoming;
    if (reverse && incomingLinks_.size() != links_.size())
        return Status::unsupported;
    if (!context.work.consume(1))
        return Status::workLimit;
    const auto& view = *views_[slot];
    RemappingSink remapped(sink, slot, view, body_, context);
    const auto expanded = reverse ? view.source.incoming({local(id.value)}, remapped, context)
                                  : view.source.expand({local(id.value)}, remapped, context);
    if (const auto status = health(context); status != Status::ready)
        return status;
    if (remapped.status() != Status::ready)
        return remapped.status();
    if (expanded != Status::ready)
        return expanded;

    // Sorted random-access table: O(log L + K) work and O(1) scratch for L
    // links and K links in the requested direction. Each resolves two child states and
    // invokes the sink. No traversal cache, and no nested child callback.
    if (!context.work.consume(std::bit_width(links_.size())))
        return Status::workLimit;
    if (reverse) {
        const auto target = [&](std::size_t index) { return links_[index].target.value; };
        const auto first = std::ranges::lower_bound(incomingLinks_, id.value, {}, target);
        for (auto entry = first; entry != incomingLinks_.end() && target(*entry) == id.value;
             ++entry) {
            if (const auto status = offerLink(*entry, sink, context); status != Status::ready)
                return status;
        }
        return Status::ready;
    }
    const auto first = std::ranges::lower_bound(
        links_, id.value, {}, [](const auto& entry) { return entry.from.value; });
    for (auto entry = first; entry != links_.end() && entry->from == id; ++entry) {
        if (const auto status =
                offerLink(static_cast<std::size_t>(entry - links_.begin()), sink, context);
            status != Status::ready)
            return status;
    }
    return Status::ready;
}

Status JoinedMovementSource::offerLink(std::size_t index,
                                       MovementTransitionSink& sink,
                                       WorkContext& context) {
    const auto proposal = link(index, context);
    if (proposal.status != Status::ready)
        return proposal.status;
    if (!sink.offer(*proposal.transition))
        return Status::invalid;
    return health(context);
}

MovementLookup JoinedMovementSource::link(std::size_t index, WorkContext& context) {
    if (!context.work.consume(1))
        return {Status::workLimit, {}};
    const auto& entry = links_[index];
    const auto from = state(entry.from, context);
    if (from.status != Status::ready)
        return {from.status, {}};
    const auto target = state(entry.target, context);
    if (target.status != Status::ready)
        return {target.status, {}};
    return {Status::ready,
            MovementTransition{entry.from,
                               entry.target,
                               {encode(linkTag, index)},
                               entry.model,
                               {*from.state, *target.state, body_, entry.duration}}};
}

MovementLookup JoinedMovementSource::describe(SearchAction action, WorkContext& context) {
    if (const auto status = health(context); status != Status::ready)
        return {status, {}};
    const auto slot = tag(action.value);
    const auto id = local(action.value);
    if (slot == linkTag)
        return id < links_.size() ? link(static_cast<std::size_t>(id), context)
                                  : MovementLookup{Status::invalid, {}};
    if (slot >= views_.size() || !views_[slot])
        return {Status::invalid, {}};
    if (!context.work.consume(1))
        return {Status::workLimit, {}};
    const auto& view = *views_[slot];
    auto proposal = view.source.describe({id}, context);
    if (const auto status = health(context); status != Status::ready)
        return {status, {}};
    if (proposal.status != Status::ready)
        return {proposal.status, {}};
    if (!proposal.transition || proposal.transition->action.value != id)
        return {Status::invalid, {}};
    if (const auto status = remap(*proposal.transition, slot, view, body_); status != Status::ready)
        return {status, {}};
    return proposal;
}
} // namespace rgn
