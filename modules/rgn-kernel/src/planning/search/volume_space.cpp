// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/volume_search.h>
#include "detail/volume_anchor.h"
#include <algorithm>
#include <array>
#include <cfenv>
#include <cmath>
#include <limits>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
struct Failure {
    Status status;
};
void require(bool condition, Status status) {
    if (!condition)
        throw Failure{status};
}
Status mapped(VolumeStatus status) {
    switch (status) {
        case VolumeStatus::ready:
            return Status::ready;
        case VolumeStatus::workLimit:
            return Status::workLimit;
        case VolumeStatus::cellLimit:
            return Status::stateLimit;
        case VolumeStatus::temporaryMemoryLimit:
        case VolumeStatus::retainedMemoryLimit:
            return Status::memoryLimit;
        case VolumeStatus::allocationFailure:
            return Status::allocationFailure;
        case VolumeStatus::numericRange:
            return Status::numericRange;
        case VolumeStatus::stale:
            return Status::stale;
        case VolumeStatus::missingData:
            return Status::missingData;
        case VolumeStatus::unsupported:
            return Status::unsupported;
        case VolumeStatus::resourceFailure:
        case VolumeStatus::callbackFailure:
            return Status::callbackFailure;
        default:
            return Status::invalid;
    }
}
template <class F>
Status attempt(WorkContext& context, F&& operation) {
    auto status = Status::ready;
    try {
        operation();
    } catch (Failure e) {
        status = e.status;
    } catch (const std::bad_alloc&) {
        status = Status::allocationFailure;
    } catch (...) {
        status = Status::callbackFailure;
    }
    return context.work.exhausted() ? Status::workLimit : status;
}
bool same(const Aabb& a, const Aabb& b) {
    return a.minimum() == b.minimum() && a.maximum() == b.maximum();
}
void valid(const Volume& volume, const VolumeCell& cell) {
    const auto low = cell.bounds.minimum(), high = cell.bounds.maximum();
    const auto domain = volume.bounds();
    require(cell.leaf && low.x < high.x && low.y < high.y && low.z < high.z
                && domain.classify(low) == PointRelation::inside
                && domain.classify(high) == PointRelation::inside
                && static_cast<unsigned>(cell.region)
                       <= static_cast<unsigned>(VolumeRegion::mixedUnknown),
            Status::invalid);
}
void requireFree(VolumeRegion region) {
    if (region == VolumeRegion::unknown || region == VolumeRegion::mixedUnknown)
        throw Failure{Status::missingData};
    if (region == VolumeRegion::mixed)
        throw Failure{Status::unsupported};
    require(region == VolumeRegion::free, Status::invalid);
}
std::optional<VolumeCell>
freeAnchor(const Volume& volume, Vec3 point, SourceRevision revision, WorkContext& context) {
    require(point.finite(), Status::invalid);
    require(volume.revision() == revision, Status::stale);
    require(std::fegetround() == FE_TONEAREST, Status::numericRange);
    const auto located = volume.locate(point, context);
    require(!context.work.exhausted(), Status::workLimit);
    require(volume.revision() == revision, Status::stale);
    require(std::fegetround() == FE_TONEAREST, Status::numericRange);
    if (located.status == VolumeStatus::outside) {
        require(volume.bounds().classify(point) != PointRelation::inside, Status::invalid);
        return {};
    }
    require(located.status == VolumeStatus::ready, mapped(located.status));
    require(bool(located.cell), Status::invalid);
    valid(volume, *located.cell);
    require(located.cell->bounds.classify(point) == PointRelation::inside, Status::invalid);
    if (located.cell->region == VolumeRegion::blocked)
        return {};
    requireFree(located.cell->region);
    return located.cell;
}
std::array<double, 3> components(Vec3 value) {
    return {value.x, value.y, value.z};
}
Vec3 vector(const std::array<double, 3>& value) {
    return {value[0], value[1], value[2]};
}
bool adjacent(const Aabb& from, const Aabb& target, unsigned axis, bool positive) {
    const auto a = components(from.minimum()), b = components(from.maximum()),
               c = components(target.minimum()), d = components(target.maximum());
    if ((positive ? b[axis] : a[axis]) != (positive ? c[axis] : d[axis]))
        return false;
    for (unsigned other = 0; other < 3; ++other)
        if (other != axis && std::max(a[other], c[other]) >= std::min(b[other], d[other]))
            return false;
    return true;
}
SearchState state(VolumeCellId cell, std::uint64_t anchors) {
    return {static_cast<std::uint64_t>(cell.value) + anchors};
}
} // namespace
SearchPresence search_detail::volumeAnchorPresence(const Volume& volume,
                                                   Vec3 point,
                                                   SourceRevision revision,
                                                   WorkContext& context) {
    bool present{};
    const auto status = attempt(
        context, [&] { present = freeAnchor(volume, point, revision, context).has_value(); });
    return {status, status == Status::ready && present};
}

SourceRevision VolumeSearchSpace::revision() const noexcept {
    return volume_.revision() == volumeRevision_
               ? revision_
               : SourceRevision{revision_.identity, revision_.revision ^ 1};
}
SearchSourceStatus VolumeSearchSpace::exhaustionStatus() const noexcept {
    if (volume_.revision() != volumeRevision_)
        return Status::stale;
    return volume_.fullyKnown() ? Status::ready : Status::missingData;
}
void VolumeSearchSpace::guard(WorkContext& context) const {
    require(!context.work.exhausted(), Status::workLimit);
    require(volume_.revision() == volumeRevision_, Status::stale);
    require(std::fegetround() == FE_TONEAREST, Status::numericRange);
    if (ports_) {
        require(!ports_->empty() && terminal_.value < ports_->size(), Status::invalid);
        require(ports_->size() <= std::numeric_limits<std::uint64_t>::max()
                                      - std::numeric_limits<std::uint32_t>::max(),
                Status::numericRange);
    } else
        require(start_.finite() && goal_.finite(), Status::invalid);
}
void VolumeSearchSpace::prepare(WorkContext& context) {
    guard(context);
    require(context.work.consume(1), Status::workLimit);
    if (ports_ || anchors_)
        return;
    const auto from = volume_.locate(start_, context);
    guard(context);
    require(from.status == VolumeStatus::ready, mapped(from.status));
    require(bool(from.cell), Status::invalid);
    valid(volume_, *from.cell);
    requireFree(from.cell->region);
    require(from.cell->bounds.classify(start_) == PointRelation::inside, Status::invalid);
    const auto to = volume_.locate(goal_, context);
    guard(context);
    require(to.status == VolumeStatus::ready, mapped(to.status));
    require(bool(to.cell), Status::invalid);
    valid(volume_, *to.cell);
    requireFree(to.cell->region);
    require(to.cell->bounds.classify(goal_) == PointRelation::inside, Status::invalid);
    if (from.cell->id == to.cell->id)
        require(same(from.cell->bounds, to.cell->bounds), Status::invalid);
    // Fixed-problem proofs only: first O(Dstart+Dgoal) work, then O(1) reuse
    // under the SAME immutable revision. O(1) retained cells, no per-query map.
    anchors_.emplace(Anchors{*from.cell, *to.cell});
}
std::uint64_t VolumeSearchSpace::anchorCount() const noexcept {
    return ports_ ? ports_->size() : 2;
}
VolumeSearchSpace::Resolved VolumeSearchSpace::anchor(std::uint64_t index, WorkContext& context) {
    if (!ports_)
        return index == 0 ? Resolved{anchors_->from, start_} : Resolved{anchors_->to, goal_};
    const auto point = (*ports_)[static_cast<std::size_t>(index)];
    const auto cell = freeAnchor(volume_, point, volumeRevision_, context);
    require(bool(cell), Status::invalid);
    return {*cell, point};
}
SearchSourceStatus VolumeSearchSpace::indexPorts(std::pmr::memory_resource& retained,
                                                 WorkContext& context) {
    return attempt(context, [&] {
        prepare(context);
        require(ports_.has_value(), Status::invalid);
        if (portIndex_)
            return;
        // A anchors, provider locate/cell costs L and C. O(A*(L+C+log A))
        // charged setup and one retained O(A) vector with a fixed shared owner.
        // Sort scratch is O(log A)
        // stack on the supported libraries, plus the provider's bounded scratch.
        // Compare two views of each leaf before caching its opaque identity.
        // No dense cell range, stored adjacency or allocator fees included.
        require(context.work.consume(ports_->size()), Status::workLimit);
        auto entries =
            std::allocate_shared<PortIndex>(std::pmr::polymorphic_allocator<PortIndex>(&retained));
        require(ports_->size() <= entries->max_size(), Status::memoryLimit);
        entries->reserve(ports_->size());
        for (std::size_t ordinal = 0; ordinal < ports_->size(); ++ordinal) {
            const auto located = anchor(ordinal, context);
            const auto canonical = volume_.cell(located.cell.id, maximumScratch_, context);
            guard(context);
            require(canonical.status == VolumeStatus::ready, mapped(canonical.status));
            require(canonical.cell && canonical.cell->id == located.cell.id && canonical.cell->leaf
                        && canonical.cell->region == VolumeRegion::free
                        && same(canonical.cell->bounds, located.cell.bounds),
                    Status::invalid);
            entries->push_back({located.cell.id, ordinal});
        }
        std::sort(entries->begin(), entries->end(), [&](const auto& left, const auto& right) {
            require(context.work.consume(1), Status::workLimit);
            return left.leaf == right.leaf ? left.ordinal < right.ordinal
                                           : left.leaf.value < right.leaf.value;
        });
        guard(context);
        portIndex_ = std::move(entries);
    });
}
VolumeSearchSpace::Resolved VolumeSearchSpace::resolve(SearchState identity, WorkContext& context) {
    prepare(context);
    const auto count = anchorCount();
    if (identity.value < count)
        return anchor(identity.value, context);
    require(identity.value - count <= std::numeric_limits<std::uint32_t>::max(), Status::invalid);
    const VolumeCellId cell{static_cast<std::uint32_t>(identity.value - count)};
    const auto result = volume_.cell(cell, maximumScratch_, context);
    guard(context);
    require(result.status == VolumeStatus::ready, mapped(result.status));
    require(result.cell && result.cell->id == cell, Status::invalid);
    valid(volume_, *result.cell);
    requireFree(result.cell->region);
    return {*result.cell, result.cell->bounds.center()};
}
VolumeSearchPosition VolumeSearchSpace::position(SearchState identity, WorkContext& context) {
    std::optional<Vec3> result;
    const auto status = attempt(context, [&] {
        if (portIndex_ && identity.value < anchorCount()) {
            prepare(context);
            result = (*ports_)[static_cast<std::size_t>(identity.value)];
        } else
            result = resolve(identity, context).position;
        guard(context);
    });
    return {status, status == Status::ready ? result : std::nullopt};
}
SearchPresence VolumeSearchSpace::presence(SearchState identity, WorkContext& context) {
    bool present{};
    const auto status = attempt(context, [&] {
        prepare(context);
        const auto count = anchorCount();
        if (identity.value < count) {
            if (!portIndex_)
                static_cast<void>(anchor(identity.value, context));
            present = true;
            return;
        }
        if (identity.value - count > std::numeric_limits<std::uint32_t>::max())
            return;
        const auto result = volume_.cell(
            {static_cast<std::uint32_t>(identity.value - count)}, maximumScratch_, context);
        guard(context);
        require(result.status == VolumeStatus::ready, mapped(result.status));
        require(result.cell && result.cell->id.value == identity.value - count, Status::invalid);
        if (!result.cell->leaf || result.cell->region == VolumeRegion::blocked)
            return;
        valid(volume_, *result.cell);
        requireFree(result.cell->region);
        present = true;
    });
    // An opaque provider error is never reinterpreted as an absent state. No
    // inference from diagnostic counts or a contiguous range of provider IDs.
    return {status, status == Status::ready && present};
}
SearchSourceStatus
VolumeSearchSpace::incoming(SearchState identity, SearchArcSink& output, WorkContext& context) {
    return attempt(context, [&] {
        const auto target = resolve(identity, context);
        if (ports_) {
            struct Reverse final : SearchTransitionSink {
                VolumeSearchSpace& owner;
                SearchState target;
                SearchArcSink& output;
                WorkContext& context;
                Reverse(VolumeSearchSpace& owner,
                        SearchState target,
                        SearchArcSink& output,
                        WorkContext& context)
                    : owner(owner), target(target), output(output), context(context) {}
                bool offer(const SearchTransition& row) override {
                    const auto accepted =
                        output.offer({row.target, target, {target.value}, row.cost, row.priority});
                    owner.guard(context);
                    return accepted;
                }
            } reverse{*this, identity, output, context};
            const auto status = connections(identity, reverse, context);
            guard(context);
            require(status == Status::ready, status);
            return;
        }
        if (identity.value == 0)
            return;
        const auto emitFrom = [&](SearchState from, Vec3 position) {
            require(context.work.consume(1), Status::workLimit);
            const auto cost = (target.position - position).length();
            require(std::isfinite(cost), Status::numericRange);
            const auto accepted = output.offer({from, identity, {identity.value}, cost, 0});
            guard(context);
            require(accepted, Status::invalid);
        };
        if (identity.value == 1) {
            if (anchors_->from.id == anchors_->to.id)
                emitFrom({0}, start_);
            emitFrom(state(anchors_->to.id, anchorCount()), anchors_->to.bounds.center());
            return;
        }
        struct ReverseFaces final : SearchTransitionSink {
            VolumeSearchSpace& owner;
            SearchState target;
            SearchArcSink& sink;
            WorkContext& context;
            ReverseFaces(VolumeSearchSpace& o, SearchState t, SearchArcSink& s, WorkContext& c)
                : owner(o), target(t), sink(s), context(c) {}
            bool offer(const SearchTransition& edge) override {
                // Goal anchor has no outgoing edges. Only symmetric geometric
                // FACES are inverted here, never a physical movement program.
                if (edge.target.value < 2)
                    return true;
                const auto accepted =
                    sink.offer({edge.target, target, {target.value}, edge.cost, edge.priority});
                owner.guard(context);
                return accepted;
            }
        } faces{*this, identity, output, context};
        // Same face traversal kernel/caps as outgoing: O(depth + visited face
        // cells), O(depth) scratch, no retained reverse graph or leaf directory.
        const auto status = connections(identity, faces, context);
        guard(context);
        require(status == Status::ready, status);
        if (target.cell.id == anchors_->from.id)
            emitFrom({0}, start_);
    });
}
SearchEvaluation VolumeSearchSpace::evaluate(SearchState identity, WorkContext& context) {
    const auto resolved = position(identity, context);
    const bool goal = ports_ ? identity == terminal_
                             : identity.value == 1 || (identity.value == 0 && start_ == goal_);
    return {resolved.status, goal, 0};
}
void VolumeSearchSpace::emit(SearchState target,
                             Vec3 position,
                             Vec3 from,
                             SearchTransitionSink& sink,
                             WorkContext& context) {
    require(context.work.consume(1), Status::workLimit);
    const auto cost = (position - from).length();
    require(std::isfinite(cost), Status::numericRange);
    const auto accepted = sink.offer({target, {target.value}, cost, 0});
    guard(context);
    require(accepted, Status::invalid);
}
void VolumeSearchSpace::emitPorts(SearchState identity,
                                  const Resolved& current,
                                  SearchTransitionSink& output,
                                  WorkContext& context) {
    const auto offer = [&](std::size_t ordinal) {
        emit({ordinal}, (*ports_)[ordinal], current.position, output, context);
    };
    if (portIndex_) {
        // A anchors, Q in this leaf: O(log A + Q) charged discovery, O(1)
        // query scratch. Retain original ordinals inside the leaf. Body/model
        // checks, provider access to the current leaf, faces and sinks are separate.
        const auto leaf = current.cell.id;
        auto port = std::lower_bound(
            portIndex_->begin(), portIndex_->end(), leaf, [&](const auto& entry, VolumeCellId key) {
                require(context.work.consume(1), Status::workLimit);
                return entry.leaf.value < key.value;
            });
        for (; port != portIndex_->end() && port->leaf == leaf; ++port) {
            require(context.work.consume(1), Status::workLimit);
            if (identity.value != port->ordinal)
                offer(port->ordinal);
        }
        return;
    }
    // The externally borrowed view needs no retained index. Match the opaque
    // leaf after locate so a point on a closed face belongs to one leaf only.
    // O(A + Q*L) work for Q bound matches and provider locate cost L.
    for (std::size_t ordinal = 0; ordinal < ports_->size(); ++ordinal) {
        require(context.work.consume(1), Status::workLimit);
        const auto point = (*ports_)[ordinal];
        require(point.finite(), Status::invalid);
        if (identity.value == ordinal
            || current.cell.bounds.classify(point) != PointRelation::inside)
            continue;
        const auto other = anchor(ordinal, context);
        if (other.cell.id == current.cell.id) {
            require(same(other.cell.bounds, current.cell.bounds), Status::invalid);
            offer(ordinal);
        }
    }
}
SearchSourceStatus VolumeSearchSpace::expand(SearchState identity,
                                             SearchTransitionSink& output,
                                             WorkContext& context) {
    return enumerate(identity, output, context, true);
}
SearchSourceStatus VolumeSearchSpace::connections(SearchState identity,
                                                  SearchTransitionSink& output,
                                                  WorkContext& context) {
    return enumerate(identity, output, context, false);
}
SearchSourceStatus VolumeSearchSpace::enumerate(SearchState identity,
                                                SearchTransitionSink& output,
                                                WorkContext& context,
                                                bool directShortcut) {
    return attempt(context, [&] {
        const auto current = resolve(identity, context);
        if (ports_) {
            emitPorts(identity, current, output, context);
            if (identity.value < anchorCount()) {
                emit(state(current.cell.id, anchorCount()),
                     current.cell.bounds.center(),
                     current.position,
                     output,
                     context);
                return;
            }
        } else {
            if (identity.value == 1 || (directShortcut && identity.value == 0 && start_ == goal_))
                return;
            if (identity.value == 0) {
                if (anchors_->from.id == anchors_->to.id) {
                    emit(goalState(), goal_, start_, output, context);
                    if (directShortcut)
                        return;
                }
                emit(state(anchors_->from.id, anchorCount()),
                     anchors_->from.bounds.center(),
                     start_,
                     output,
                     context);
                return;
            }
            if (current.cell.id == anchors_->to.id)
                emit(goalState(), goal_, current.position, output, context);
        }
        struct Neighbors final : VolumeCellSink {
            VolumeSearchSpace& owner;
            const Resolved& from;
            SearchTransitionSink& output;
            WorkContext& context;
            unsigned axis;
            bool positive;
            Status failure{Status::ready};
            Neighbors(VolumeSearchSpace& owner,
                      const Resolved& from,
                      SearchTransitionSink& output,
                      WorkContext& context,
                      unsigned axis,
                      bool positive)
                : owner(owner), from(from), output(output), context(context), axis(axis),
                  positive(positive) {}
            bool offer(const VolumeCell& target) override {
                if (failure != Status::ready)
                    return false;
                failure = attempt(context, [&] {
                    owner.guard(context);
                    valid(owner.volume_, target);
                    if (target.id == from.cell.id) {
                        require(same(target.bounds, from.cell.bounds), Status::invalid);
                        return;
                    }
                    if (target.region != VolumeRegion::free
                        || !adjacent(from.cell.bounds, target.bounds, axis, positive))
                        return;
                    owner.emit(state(target.id, owner.anchorCount()),
                               target.bounds.center(),
                               from.position,
                               output,
                               context);
                });
                return failure == Status::ready;
            }
        };
        // Six fixed faces: O(D + sum Vface) domain work, O(D) bounded temporary
        // traversal + O(1) owner/cache, no retained edges or world copy. Unequal
        // leaf sizes allowed; strictly positive tangential overlap excludes
        // corners/edges. Sink/A* adjacency scratch and allocator costs separate.
        for (unsigned axis = 0; axis < 3; ++axis)
            for (bool positive : {false, true}) {
                auto low = components(current.cell.bounds.minimum()),
                     high = components(current.cell.bounds.maximum());
                low[axis] = high[axis] = positive ? high[axis] : low[axis];
                const auto face = Aabb::fromCorners(vector(low), vector(high));
                require(bool(face), Status::numericRange);
                Neighbors sink{*this, current, output, context, axis, positive};
                const auto visited = volume_.visit(*face, sink, maximumScratch_, context);
                guard(context);
                require(sink.failure == Status::ready, sink.failure);
                require(visited.status == VolumeStatus::ready, mapped(visited.status));
            }
    });
}
} // namespace rgn
