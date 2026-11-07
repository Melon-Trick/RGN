// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/neighborhood.h>
#include "../builtins.h"
#include <rgn/support/quota_resource.h>
#include "../../../support/shared_resource_allocator.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <limits>
#include <vector>

namespace rgn {
namespace {
using Status = NeighborStatus;
struct Failure {
    Status status;
};
void require(bool value, Status status) {
    if (!value)
        throw Failure{status};
}
void charge(WorkBudget& work, std::uint64_t amount = 1) {
    require(work.consume(amount), Status::workLimit);
}
bool valid(SourceRevision r) {
    return r.identity && r.revision;
}
bool contained(const Aabb& query, const Aabb& coverage) {
    return coverage.classify(query.minimum()) == PointRelation::inside
           && coverage.classify(query.maximum()) == PointRelation::inside;
}
double component(Vec3 value, unsigned axis) {
    return std::array{value.x, value.y, value.z}[axis];
}
struct Node {
    Aabb bounds;
    std::uint32_t escape, first, count;
};
class BvhNeighbors final : public NeighborSource {
public:
    BvhNeighbors(NeighborDescription description, std::pmr::memory_resource& memory)
        : description_(std::move(description)), actors_(&memory), order_(&memory), nodes_(&memory) {
    }
    const NeighborDescription& description() const noexcept override {
        return description_;
    }
    std::span<const NeighborObservation> observations() const noexcept override {
        return actors_;
    }
    NeighborBuildStatistics statistics() const noexcept override {
        return statistics_;
    }
    NeighborQueryResult query(const NeighborQuery& query,
                              std::span<std::size_t> output,
                              WorkBudget& work) const noexcept override {
        NeighborQueryResult result{Status::ready, 0, 0, {}};
        const auto before = work.used();
        try {
            charge(work);
            require(valid(query.population) && valid(query.frame) && std::isfinite(query.time)
                        && (!query.excluded || query.excluded->value),
                    Status::invalidInput);
            require(query.population == description_.revision, Status::stale);
            require(query.frame == description_.frame, Status::incompatibleFrame);
            require(query.time >= description_.sampledAt && query.time <= description_.validUntil,
                    Status::stale);
            require(description_.coverage && contained(query.envelope, *description_.coverage),
                    Status::missingCoverage);
            std::size_t required{};
            std::uint64_t matches{};
            const bool fitsMask = order_.size() <= std::numeric_limits<std::uint64_t>::digits;
            if (fitsMask) {
                // The DFS leaves visit disjoint, increasing permutation ranges.
                // One bit per offset preserves that order without a second walk.
                // V node tests, B body tests, K outputs: O(V+B+K) time and one
                // machine word of scratch for up to its bit width of actors.
                walk(query, result.statistics, &work, [&](std::size_t offset) {
                    matches |= std::uint64_t{1} << offset;
                });
                required = static_cast<std::size_t>(std::popcount(matches));
            } else {
                walk(query, result.statistics, &work, [&](std::size_t) { ++required; });
            }
            result.requiredCount = required;
            require(required <= output.size(), Status::outputLimit);
            if (matches) {
                // Reserve every emission before touching the caller buffer,
                // as on the large-query path. No allocation or shared mutation.
                charge(work, required);
                while (matches) {
                    const auto offset = std::countr_zero(matches);
                    output[result.count++] = order_[offset];
                    matches &= matches - 1;
                }
            } else if (required != 0) {
                // V node tests, B body tests and K emissions. The second walk
                // is identical over immutable data: reserve V+B+K BEFORE any
                // caller-buffer write. Failure leaves the whole buffer intact.
                // O(V+B+K) time (two passes), O(1) local/retained query memory;
                // no heap, sort, callback or per-agent index copy. Worst O(N),
                // not universally logarithmic. Allocator/build costs excluded.
                charge(work,
                       result.statistics.visitedNodes + result.statistics.testedBodies + required);
                walk(query, result.statistics, nullptr, [&](std::size_t offset) {
                    output[result.count++] = order_[offset];
                });
            }
        } catch (Failure failure) {
            result.status = failure.status;
        } catch (...) {
            result.status = Status::resourceFailure;
        }
        result.statistics.work = work.used() - before;
        return result;
    }
    template <class Offer>
    void walk(const NeighborQuery& query,
              NeighborQueryStatistics& statistics,
              WorkBudget* work,
              Offer offer) const {
        std::size_t node{};
        while (node < nodes_.size()) {
            if (work)
                charge(*work);
            ++statistics.visitedNodes;
            const auto& current = nodes_[node];
            if (!current.bounds.overlaps(query.envelope)) {
                node = current.escape;
                continue;
            }
            for (std::size_t i = current.first; i < current.first + current.count; ++i) {
                if (work)
                    charge(*work);
                ++statistics.testedBodies;
                const auto index = order_[i];
                const auto& actor = actors_[index];
                if ((!query.excluded || query.excluded->value != actor.observation.body.value)
                    && actor.envelope.overlaps(query.envelope))
                    offer(i);
            }
            ++node;
        }
    }
    void branch(std::size_t begin, std::size_t end, std::size_t maximumLeaf, WorkBudget& work) {
        charge(work);
        auto bounds = actors_[order_[begin]].envelope;
        for (auto i = begin + 1; i < end; ++i) {
            charge(work);
            bounds = bounds.merged(actors_[order_[i]].envelope);
        }
        const auto current = nodes_.size();
        nodes_.push_back({bounds, 0, 0, 0});
        if (end - begin <= maximumLeaf) {
            nodes_[current].first = static_cast<std::uint32_t>(begin);
            nodes_[current].count = static_cast<std::uint32_t>(end - begin);
        } else {
            // Half-extents avoid overflow of max-min for valid extreme AABBs.
            const auto extent = bounds.maximum() / 2 - bounds.minimum() / 2;
            unsigned axis{};
            for (unsigned candidate = 1; candidate < 3; ++candidate)
                if (component(extent, candidate) > component(extent, axis))
                    axis = candidate;
            const auto mid = begin + (end - begin) / 2;
            std::nth_element(order_.begin() + begin,
                             order_.begin() + mid,
                             order_.begin() + end,
                             [&](auto a, auto b) {
                                 charge(work);
                                 const auto x = component(actors_[a].envelope.center(), axis);
                                 const auto y = component(actors_[b].envelope.center(), axis);
                                 return x < y
                                        || (x == y
                                            && actors_[a].observation.body.value
                                                   < actors_[b].observation.body.value);
                             });
            branch(begin, mid, maximumLeaf, work);
            branch(mid, end, maximumLeaf, work);
        }
        nodes_[current].escape = static_cast<std::uint32_t>(nodes_.size());
    }
    NeighborDescription description_;
    std::pmr::vector<NeighborObservation> actors_;
    std::pmr::vector<std::uint32_t> order_;
    std::pmr::vector<Node> nodes_;
    NeighborBuildStatistics statistics_{};
};
std::size_t nodeCount(std::size_t count, std::size_t leaf, WorkBudget& work) {
    charge(work);
    if (count == 0)
        return 0;
    if (count <= leaf)
        return 1;
    return 1 + nodeCount(count / 2, leaf, work) + nodeCount(count - count / 2, leaf, work);
}
} // namespace
NeighborBuild neighbor_detail::buildBvhNeighbors(std::span<const NeighborObservation> observations,
                                                 const NeighborDescription& description,
                                                 NeighborLimits limits,
                                                 WorkBudget& work,
                                                 std::pmr::memory_resource& upstream) noexcept {
    NeighborBuild result{Status::invalidInput, {}, {}};
    const auto before = work.used();
    std::shared_ptr<QuotaResource> memory;
    try {
        charge(work);
        require(limits.maximumLeafActors > 0, Status::invalidSettings);
        require(valid(description.revision) && valid(description.frame)
                    && std::isfinite(description.sampledAt) && std::isfinite(description.validUntil)
                    && description.sampledAt <= description.validUntil,
                Status::invalidInput);
        const auto count = observations.size();
        require(count <= limits.maximumActors, Status::actorLimit);
        require(count <= (std::uint64_t(std::numeric_limits<std::uint32_t>::max()) + 1) / 2,
                Status::numericRange);
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumRetainedBytes,
            upstream);
        auto data = std::allocate_shared<BvhNeighbors>(
            detail::SharedResourceAllocator<BvhNeighbors>(memory), description, *memory);
        auto& statistics = data->statistics_;
        statistics.controlBytes = memory->resident();
        statistics.quotaControlBytes = sizeof(QuotaResource);
        const auto nodes = nodeCount(count, limits.maximumLeafActors, work);
        // N observations, one 32-bit identity permutation and M<=2N-1 nodes.
        // Expected O(N log N) build (std::nth_element average-linear), O(N+M)
        // retained memory, O(log N) build/STL call stack outside PMR. Exact
        // capacities avoid speculative vector growth; no body duplicated by
        // spatial overlap. Comparisons/merges charged; allocation/STL moves are
        // additional work, not a preemptive CPU deadline. Resource bookkeeping
        // and allocator metadata are excluded from the logical arrays' sizes.
        data->actors_.reserve(count);
        data->order_.reserve(count);
        data->nodes_.reserve(nodes);
        for (std::size_t index = 0; index < count; ++index) {
            charge(work);
            const auto& actor = observations[index];
            const auto& observed = actor.observation;
            require(observed.body.value && valid(observed.source) && observed.version
                        && observed.time == description.sampledAt
                        && observed.state.position.finite() && observed.state.velocity.finite()
                        && (!observed.owner || valid(*observed.owner))
                        && (actor.knowledge == NeighborKnowledge::positionOnly
                            || actor.knowledge == NeighborKnowledge::linearVelocity)
                        && (!actor.reciprocalPolicy
                            || (valid(*actor.reciprocalPolicy)
                                && actor.knowledge == NeighborKnowledge::linearVelocity)),
                    Status::invalidInput);
            data->actors_.push_back(actor);
            data->order_.push_back(static_cast<std::uint32_t>(index));
        }
        std::sort(data->order_.begin(), data->order_.end(), [&](auto a, auto b) {
            charge(work);
            return data->actors_[a].observation.body.value
                   < data->actors_[b].observation.body.value;
        });
        for (std::size_t i = 1; i < count; ++i) {
            charge(work);
            require(data->actors_[data->order_[i - 1]].observation.body.value
                        != data->actors_[data->order_[i]].observation.body.value,
                    Status::duplicateBody);
        }
        if (count)
            data->branch(0, count, limits.maximumLeafActors, work);
        statistics.actors = count;
        statistics.work = work.used() - before;
        statistics.nodes = nodes;
        statistics.observationBytes = count * sizeof(NeighborObservation);
        statistics.indexBytes = count * sizeof(std::uint32_t) + nodes * sizeof(Node);
        statistics.retainedBytes = memory->resident();
        statistics.peakRetainedBytes = memory->peak();
        result.source = data;
        result.status = Status::ready;
        result.statistics = statistics;
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status =
            memory && memory->exhausted() ? Status::memoryLimit : Status::allocationFailure;
    } catch (...) {
        result.status = Status::resourceFailure;
    }
    result.statistics.work = work.used() - before;
    if (memory)
        result.statistics.peakRetainedBytes = memory->peak();
    return result;
}
} // namespace rgn
