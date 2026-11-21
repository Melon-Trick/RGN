// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/ground_movement.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace rgn {
namespace {
struct Failure {
    SearchSourceStatus status;
};
void require(bool condition, SearchSourceStatus failure) {
    if (!condition)
        throw Failure{failure};
}
struct Choice {
    std::shared_ptr<const MovementModel> model;
    double distance, duration;
};
class ProposalIndex {
public:
    explicit ProposalIndex(std::pmr::memory_resource& memory) : bounds_(&memory) {}

    void build(std::span<const MovementState> states, WorkBudget& work) {
        if (states.size() <= leafSize)
            return;
        const auto leaves = leafCount(states.size());
        // N states and L=ceil(N/leafSize) leaves. Build O(N+L) time, exactly
        // 2L-1 retained AABBs, O(log L) call stack and no PMR scratch. Each
        // bound and each additional leaf point is charged, excluding allocator
        // costs. Contiguous ID blocks retain the original order without a sort.
        bounds_.reserve(2 * leaves - 1);
        branch(states, 0, leaves, work);
        // Even the diagonal stays finite inside this component-wise bound.
        // Otherwise scan in canonical order to preserve an overflow status
        // that a remote pruned subtree could have produced.
        canPrune_ = safeExtent(bounds_.front());
    }

    bool canPruneWith(std::span<const MovementState> anchors) const noexcept {
        if (!canPrune_)
            return false;
        auto bounds = bounds_.front();
        for (const auto& anchor : anchors)
            bounds = bounds.merged(pointBounds(anchor.position));
        return safeExtent(bounds);
    }

    template <class Offer>
    SearchSourceStatus visit(
        std::size_t count, Vec3 origin, double reach, WorkBudget& work, const Offer& offer) const {
        if (canPrune_)
            return walk(0, 0, leafCount(count), count, origin, maximumGap(reach), work, offer);
        for (std::size_t target = 0; target < count; ++target) {
            const auto status = offer(target);
            if (status != SearchSourceStatus::ready)
                return status;
        }
        return SearchSourceStatus::ready;
    }

private:
    static constexpr std::size_t leafSize = 8;

    static double maximumGap(double reach) noexcept {
        using Limits = std::numeric_limits<double>;
        static_assert(Limits::is_iec559 && Limits::radix == 2);
        // For a finite nonnegative reach, doubling is exact up to max().
        // Indexed extents make all gap subtractions finite, so saturation
        // preserves the old no-pruning result without overflowing.
        if (reach >= Limits::max() / 2)
            return Limits::max();
        const auto doubled = reach * 2;
        if (reach < Limits::min()) {
            // Halving the very next gap can round back to a subnormal
            // reach (or zero). The second successor is at least two
            // subnormal steps away, so it cannot round back.
            const auto next = std::nextafter(doubled, Limits::max());
            if (next / 2 <= reach)
                return next;
        }
        return doubled;
    }

    static bool safeExtent(const Aabb& bounds) noexcept {
        constexpr auto safeSpan = std::numeric_limits<double>::max() / 4;
        const auto extent = bounds.maximum() - bounds.minimum();
        return std::max({extent.x, extent.y, extent.z}) <= safeSpan;
    }
    static std::size_t leafCount(std::size_t count) noexcept {
        return (count - 1) / leafSize + 1;
    }
    static Aabb pointBounds(Vec3 point) noexcept {
        return *Aabb::fromCorners(point, point);
    }
    void branch(std::span<const MovementState> states,
                std::size_t begin,
                std::size_t end,
                WorkBudget& work) {
        require(work.consume(1), SearchSourceStatus::workLimit);
        const auto node = bounds_.size(), first = begin * leafSize;
        bounds_.push_back(pointBounds(states[first].position));
        if (end - begin == 1) {
            const auto count = std::min(leafSize, states.size() - first);
            for (std::size_t i = 1; i < count; ++i) {
                require(work.consume(1), SearchSourceStatus::workLimit);
                bounds_[node] = bounds_[node].merged(pointBounds(states[first + i].position));
            }
            return;
        }
        const auto middle = begin + (end - begin) / 2;
        branch(states, begin, middle, work);
        const auto right = bounds_.size();
        branch(states, middle, end, work);
        bounds_[node] = bounds_[node + 1].merged(bounds_[right]);
    }

    template <class Offer>
    SearchSourceStatus walk(std::size_t node,
                            std::size_t begin,
                            std::size_t end,
                            std::size_t stateCount,
                            const Vec3& origin,
                            double gapLimit,
                            WorkBudget& work,
                            const Offer& offer) const {
        if (!work.consume(1))
            return SearchSourceStatus::workLimit;
        const auto low = bounds_[node].minimum(), high = bounds_[node].maximum();
        // For V visited boxes, replace V six-way reductions and divisions
        // with one O(1) threshold and up to six comparisons per box. The
        // same boxes are charged and visited in order, using the same
        // O(log L) stack for L leaves and no added temporary or retained
        // storage. Exact distance and callback costs are separate.
        if (low.x - origin.x > gapLimit || origin.x - high.x > gapLimit
            || low.y - origin.y > gapLimit || origin.y - high.y > gapLimit
            || low.z - origin.z > gapLimit || origin.z - high.z > gapLimit)
            return SearchSourceStatus::ready;
        if (end - begin == 1) {
            const auto first = begin * leafSize;
            const auto count = std::min(leafSize, stateCount - first);
            for (std::size_t i = 0; i < count; ++i) {
                const auto status = offer(first + i);
                if (status != SearchSourceStatus::ready)
                    return status;
            }
            return SearchSourceStatus::ready;
        }
        const auto middle = begin + (end - begin) / 2;
        const auto left = walk(node + 1, begin, middle, stateCount, origin, gapLimit, work, offer);
        if (left != SearchSourceStatus::ready)
            return left;
        // Preorder with a full binary left subtree containing 2*(middle-begin)-1
        // nodes. The right child offset needs no stored child IDs or pointers.
        return walk(
            node + 2 * (middle - begin), middle, end, stateCount, origin, gapLimit, work, offer);
    }

    std::pmr::vector<Aabb> bounds_;
    bool canPrune_{};
};
} // namespace

class GroundSampleSet {
public:
    GroundSampleSet(const GroundMesh& mesh,
                    GroundStateSampler& sampler,
                    GroundMovementLimits limits,
                    std::pmr::memory_resource& upstream)
        : mesh(mesh), sampler(sampler), meshRevision(mesh.revision()),
          samplerRevision(sampler.revision()), memory(limits.maximumBytes, upstream),
          states(&memory), index(memory) {}
    bool current() const noexcept {
        return mesh.revision() == meshRevision && sampler.revision() == samplerRevision;
    }
    GroundMovementStatistics statistics(std::uint64_t work) const noexcept {
        return {work, states.size(), 0, memory.resident(), memory.peak(), sizeof(GroundSampleSet)};
    }
    const GroundMesh& mesh;
    GroundStateSampler& sampler;
    const SourceRevision meshRevision, samplerRevision;
    QuotaResource memory;
    std::pmr::vector<MovementState> states;
    ProposalIndex index;
};

namespace {
template <class Interface>
class Source : public Interface {
public:
    Source(const GroundMesh& mesh,
           GroundStateSampler& sampler,
           MovementBody body,
           GroundMovementLimits limits,
           SourceRevision revision,
           std::pmr::memory_resource& upstream,
           std::shared_ptr<const GroundSampleSet> samples = {})
        : mesh_(mesh), sampler_(sampler), body_(body), revision_(revision),
          meshRevision_(mesh.revision()), samplerRevision_(sampler.revision()),
          samples_(std::move(samples)), memory(limits.maximumBytes, upstream), nodes(&memory),
          choices(&memory), index_(memory) {}
    bool current() const noexcept {
        return mesh_.revision() == meshRevision_ && sampler_.revision() == samplerRevision_
               && (!samples_ || samples_->current());
    }
    SourceRevision revision() const noexcept override {
        return current() ? revision_ : SourceRevision{revision_.identity, revision_.revision ^ 1};
    }
    std::size_t stateCount() const noexcept {
        return nodes.size() + (samples_ ? samples_->states.size() : 0);
    }
    const MovementState& nodeAt(std::size_t index) const noexcept {
        return index < nodes.size() ? nodes[index] : samples_->states[index - nodes.size()];
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        if (!current())
            return {SearchSourceStatus::stale, {}};
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= stateCount())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, nodeAt(static_cast<std::size_t>(id.value))};
    }
    SearchPresence presence(SearchState id, WorkContext& context) override {
        if (!current())
            return {SearchSourceStatus::stale, false};
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, false};
        return {SearchSourceStatus::ready, id.value < stateCount()};
    }
    SearchSourceStatus
    expand(SearchState id, MovementTransitionSink& sink, WorkContext& context) override {
        return incident(id, false, sink, context);
    }
    SearchSourceStatus
    incoming(SearchState id, MovementTransitionSink& sink, WorkContext& context) override {
        return incident(id, true, sink, context);
    }
    SearchSourceStatus
    incident(SearchState id, bool incoming, MovementTransitionSink& sink, WorkContext& context) {
        if (!current())
            return SearchSourceStatus::stale;
        const auto count = stateCount();
        if (id.value >= count)
            return SearchSourceStatus::invalid;
        const auto origin = nodeAt(id.value).position;
        // V visited bounds, S states in selected leaves, R states in maximum
        // reach and C model/duration choices. O(V+S+R*C) time excluding sink,
        // validation and allocation costs. Worst case O(N*C+N), O(log N) stack,
        // no query allocation or retained per-edge data. The linear path for
        // small sources or unsafe extents takes O(1) stack and visits all N.
        const auto offer = [&](std::size_t target) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            if (target == id.value)
                return SearchSourceStatus::ready;
            const auto distance = (nodeAt(target).position - origin).length();
            if (!std::isfinite(distance))
                return SearchSourceStatus::numericRange;
            if (distance > maximumDistance_)
                return SearchSourceStatus::ready;
            for (std::size_t option = 0; option < choices.size(); ++option) {
                if (!context.work.consume(1))
                    return SearchSourceStatus::workLimit;
                if (distance > choices[option].distance)
                    continue;
                const auto from = incoming ? target : id.value, to = incoming ? id.value : target;
                const SearchAction action{(from * count + to) * choices.size() + option};
                if (!sink.offer(transition(from, to, option, action)))
                    return SearchSourceStatus::invalid;
                if (!current())
                    return SearchSourceStatus::stale;
            }
            return SearchSourceStatus::ready;
        };
        if (!samples_ || !pruneSamples_)
            return index_.visit(count, origin, maximumDistance_, context.work, offer);
        // H anchors are visited first, followed by the immutable index over
        // N samples. O(H) added traversal, O(1) storage, identical ID order.
        for (std::size_t anchor = 0; anchor < nodes.size(); ++anchor) {
            const auto status = offer(anchor);
            if (status != SearchSourceStatus::ready)
                return status;
        }
        return samples_->index.visit(
            samples_->states.size(),
            origin,
            maximumDistance_,
            context.work,
            [&](std::size_t sample) { return offer(nodes.size() + sample); });
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        if (!current())
            return {SearchSourceStatus::stale, {}};
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        const auto count = stateCount();
        if (!count || choices.empty())
            return {SearchSourceStatus::invalid, {}};
        const auto option = action.value % choices.size(), pair = action.value / choices.size();
        const auto from = pair / count, target = pair % count;
        if (from >= count || from == target)
            return {SearchSourceStatus::invalid, {}};
        const auto distance = (nodeAt(target).position - nodeAt(from).position).length();
        if (!std::isfinite(distance))
            return {SearchSourceStatus::numericRange, {}};
        if (distance > choices[option].distance)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, transition(from, target, option, action)};
    }
    GroundMovementStatistics statistics(std::uint64_t work) const noexcept {
        return {
            work, stateCount(), choices.size(), memory.resident(), memory.peak(), sizeof(Source)};
    }
    void buildIndex(double maximumDistance, WorkBudget& work) {
        maximumDistance_ = maximumDistance;
        if (samples_) {
            // Only a combined finite extent can exclude a remote sampled
            // norm overflow. O(H) charged work, no copied sample bounds.
            require(work.consume(nodes.size()), SearchSourceStatus::workLimit);
            pruneSamples_ = samples_->index.canPruneWith(nodes);
        } else if (!choices.empty())
            index_.build(nodes, work);
    }

private:
    MovementTransition transition(std::size_t from,
                                  std::size_t target,
                                  std::size_t option,
                                  SearchAction action) const {
        return {{from},
                {target},
                action,
                choices[option].model,
                {nodeAt(from), nodeAt(target), body_, choices[option].duration}};
    }
    const GroundMesh& mesh_;
    GroundStateSampler& sampler_;
    MovementBody body_;
    SourceRevision revision_, meshRevision_, samplerRevision_;
    std::shared_ptr<const GroundSampleSet> samples_;

public:
    QuotaResource memory;
    std::pmr::vector<MovementState> nodes;
    std::pmr::vector<Choice> choices;

private:
    ProposalIndex index_;
    double maximumDistance_{};
    bool pruneSamples_{};
};

class OwnedSource final : public Source<GroundMovementSource> {
public:
    OwnedSource(const GroundMesh& mesh,
                GroundStateSampler& sampler,
                MovementBody body,
                GroundMovementSettings settings,
                GroundMovementLimits limits,
                SourceRevision revision,
                std::pmr::memory_resource& upstream)
        : Source(mesh, sampler, body, limits, revision, upstream),
          surface_{&mesh, settings.maximumProjectionDistance} {}
    std::span<const MovementState> states() const noexcept override {
        return nodes;
    }
    std::optional<GroundCorridorSurface> corridorSurface() const noexcept override {
        return surface_;
    }

private:
    GroundCorridorSurface surface_;
};
class StateSink final : public GroundStateSink {
public:
    StateSink(std::pmr::vector<MovementState>& states,
              std::size_t maximumStates,
              Vec3 point,
              double distance,
              WorkBudget& work)
        : states_(states), maximumStates_(maximumStates), point_(point), distance_(distance),
          work_(work) {}
    bool offer(const MovementState& state) override {
        if (status_ != SearchSourceStatus::ready)
            return false;
        if (!work_.consume(1))
            return fail(SearchSourceStatus::workLimit);
        if (!state.position.finite() || !state.velocity.finite() || !state.support)
            return fail(SearchSourceStatus::invalid);
        const auto distance = (state.position - point_).length();
        if (!std::isfinite(distance))
            return fail(SearchSourceStatus::numericRange);
        if (distance > distance_)
            return fail(SearchSourceStatus::invalid);
        if (states_.size() >= maximumStates_)
            return fail(SearchSourceStatus::stateLimit);
        states_.push_back(state);
        return true;
    }
    SearchSourceStatus status() const noexcept {
        return status_;
    }

private:
    bool fail(SearchSourceStatus status) {
        status_ = status;
        return false;
    }
    std::pmr::vector<MovementState>& states_;
    std::size_t maximumStates_;
    Vec3 point_;
    double distance_;
    WorkBudget& work_;
    SearchSourceStatus status_{SearchSourceStatus::ready};
};
template <class Owner>
void healthy(const Owner& source, const WorkBudget& work) {
    require(!work.exhausted(), SearchSourceStatus::workLimit);
    require(!source.memory.exhausted(), SearchSourceStatus::memoryLimit);
    require(!source.memory.allocationFailed(), SearchSourceStatus::allocationFailure);
    require(source.current(), SearchSourceStatus::stale);
}

void checkSettings(GroundMovementSettings settings) {
    require(std::isfinite(settings.edgeSpacing) && settings.edgeSpacing > 0
                && std::isfinite(settings.maximumProjectionDistance)
                && settings.maximumProjectionDistance >= 0,
            SearchSourceStatus::invalid);
}

template <class Owner>
void sampleStates(Owner& owner,
                  const GroundMesh& mesh,
                  GroundStateSampler& sampler,
                  GroundMovementSettings settings,
                  std::size_t maximumStates,
                  std::pmr::vector<MovementState>& states,
                  WorkBudget& work) {
    const auto charge = [&] { require(work.consume(1), SearchSourceStatus::workLimit); };
    const auto polygons = mesh.polygons();
    const auto corners = mesh.corners();
    const auto vertices = mesh.vertices();
    require(polygons.size() <= std::numeric_limits<std::uint32_t>::max(),
            SearchSourceStatus::numericRange);
    // Scratch is distinct from retained node/option vectors but shares the
    // same construction byte cap. Standard arena cleanup handles callbacks
    // throwing after allocating; release at every completed sample.
    std::pmr::monotonic_buffer_resource scratch(&owner.memory);
    WorkContext context{work, scratch};
    const auto sample = [&](std::uint32_t polygon, Vec3 point) {
        charge();
        healthy(owner, work);
        const auto world = mesh.frame().toWorld(point);
        require(bool(world), SearchSourceStatus::numericRange);
        StateSink sink(states, maximumStates, *world, settings.maximumProjectionDistance, work);
        const auto status = sampler.sample(mesh, polygon, point, sink, context);
        healthy(owner, work);
        require(sink.status() == SearchSourceStatus::ready, sink.status());
        require(status == SearchSourceStatus::ready, status);
        scratch.release();
    };
    // P polygons, E directed corners, S generated geometry locations and N
    // accepted state variants: O(P+E+S+N) plus callbacks/allocations; retained
    // O(N+C), arena transient overhead explicitly quota-accounted. No eager
    // edge graph, deduplication tolerance, or automatic coarsening at limits.
    for (std::size_t index = 0; index < polygons.size(); ++index) {
        charge();
        const auto& polygon = polygons[index];
        require(polygon.center.finite() && polygon.cornerCount >= 3
                    && polygon.firstCorner <= corners.size()
                    && polygon.cornerCount <= corners.size() - polygon.firstCorner,
                SearchSourceStatus::invalid);
        sample(static_cast<std::uint32_t>(index), polygon.center);
        for (std::size_t edge = 0; edge < polygon.cornerCount; ++edge) {
            charge();
            const auto a = corners[polygon.firstCorner + edge].vertex;
            const auto b = corners[polygon.firstCorner + (edge + 1) % polygon.cornerCount].vertex;
            require(a < vertices.size() && b < vertices.size() && vertices[a].finite()
                        && vertices[b].finite(),
                    SearchSourceStatus::invalid);
            const auto delta = vertices[b] - vertices[a];
            const auto length = delta.length();
            require(std::isfinite(length) && length > 0, SearchSourceStatus::numericRange);
            const auto steps = std::max(1., std::ceil(length / settings.edgeSpacing));
            require(std::isfinite(steps)
                        && steps < std::ldexp(1., std::numeric_limits<std::size_t>::digits),
                    SearchSourceStatus::numericRange);
            const auto count = static_cast<std::size_t>(steps);
            for (std::size_t step = 0; step < count; ++step) {
                const auto point =
                    vertices[a] + delta * (static_cast<double>(step) / static_cast<double>(count));
                require(point.finite(), SearchSourceStatus::numericRange);
                sample(static_cast<std::uint32_t>(index), point);
            }
        }
    }
}

template <class Interface>
double appendChoices(Source<Interface>& source,
                     std::span<const MovementChoice> choices,
                     WorkBudget& work) {
    const auto charge = [&]() { require(work.consume(1), SearchSourceStatus::workLimit); };
    double maximumDistance{};
    for (const auto& choice : choices) {
        charge();
        require(bool(choice.model) && std::isfinite(choice.maximumDistance)
                    && choice.maximumDistance >= 0 && !choice.durations.empty(),
                SearchSourceStatus::invalid);
        maximumDistance = std::max(maximumDistance, choice.maximumDistance);
        for (const auto duration : choice.durations) {
            charge();
            require(std::isfinite(duration) && duration > 0, SearchSourceStatus::invalid);
            source.choices.push_back({choice.model, choice.maximumDistance, duration});
        }
    }
    return maximumDistance;
}

template <class Interface>
void appendAnchors(Source<Interface>& source,
                   std::span<const MovementState> anchors,
                   std::size_t maximumAnchors,
                   WorkBudget& work) {
    // H exact anchors add O(H) time/storage under the source quota.
    // Their states still need the same physical validation as sampled states.
    for (const auto& anchor : anchors) {
        healthy(source, work);
        StateSink sink(source.nodes, maximumAnchors, anchor.position, 0, work);
        const auto accepted = sink.offer(anchor);
        require(accepted, sink.status());
    }
}

template <class Interface>
void finalizeSource(Source<Interface>& source, double maximumDistance, WorkBudget& work) {
    // Action IDs encode (from,target,option), including sparse unused pairs.
    // Refuse overflow rather than alias states/actions. Integer identities
    // are structural, not a behavioral coordinate quantization.
    const auto n = static_cast<std::uint64_t>(source.stateCount()),
               c = static_cast<std::uint64_t>(source.choices.size());
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    require(n == 0 || n <= maximum / n, SearchSourceStatus::numericRange);
    require(c == 0 || n * n <= maximum / c, SearchSourceStatus::numericRange);
    source.buildIndex(maximumDistance, work);
}

template <class Owner>
GroundMovementStatistics finishBuild(const Owner* owner,
                                     WorkBudget& work,
                                     std::uint64_t before,
                                     SearchSourceStatus& status) {
    GroundMovementStatistics statistics{work.used() - before};
    if (!owner)
        return statistics;
    try {
        healthy(*owner, work);
    } catch (const Failure& failure) {
        status = failure.status;
    }
    statistics = owner->statistics(work.used() - before);
    if (status != SearchSourceStatus::ready) {
        statistics.residentBytes = 0;
        statistics.controlBytes = 0;
    }
    return statistics;
}
}
GroundMovementBuild buildGroundMovementSource(const GroundMesh& mesh,
                                              GroundStateSampler& sampler,
                                              std::span<const MovementChoice> choices,
                                              MovementBody body,
                                              GroundMovementSettings settings,
                                              GroundMovementLimits limits,
                                              SourceRevision revision,
                                              WorkBudget& work,
                                              std::pmr::memory_resource& upstream,
                                              std::span<const MovementState> anchors) {
    GroundMovementBuild result{SearchSourceStatus::invalid, {}, {}};
    const auto before = work.used();
    std::unique_ptr<OwnedSource> source;
    try {
        checkSettings(settings);
        source = std::make_unique<OwnedSource>(
            mesh, sampler, body, settings, limits, revision, upstream);
        const auto maximumDistance = appendChoices(*source, choices, work);
        appendAnchors(*source, anchors, limits.maximumStates, work);
        sampleStates(*source, mesh, sampler, settings, limits.maximumStates, source->nodes, work);
        finalizeSource(*source, maximumDistance, work);
        healthy(*source, work);
        result.status = SearchSourceStatus::ready;
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = source && source->memory.exhausted()
                            ? SearchSourceStatus::memoryLimit
                            : SearchSourceStatus::allocationFailure;
    } catch (...) {
        result.status = SearchSourceStatus::callbackFailure;
    }
    result.statistics = finishBuild(source.get(), work, before, result.status);
    if (result.status == SearchSourceStatus::ready)
        result.source = std::move(source);
    return result;
}

GroundSampleBuild buildGroundSampleSet(const GroundMesh& mesh,
                                       GroundStateSampler& sampler,
                                       GroundMovementSettings settings,
                                       GroundMovementLimits limits,
                                       WorkBudget& work,
                                       std::pmr::memory_resource& upstream) {
    GroundSampleBuild result{SearchSourceStatus::invalid, {}, {}};
    const auto before = work.used();
    std::shared_ptr<GroundSampleSet> samples;
    try {
        checkSettings(settings);
        samples = std::make_shared<GroundSampleSet>(mesh, sampler, limits, upstream);
        sampleStates(
            *samples, mesh, sampler, settings, limits.maximumStates, samples->states, work);
        samples->index.build(samples->states, work);
        result.status = SearchSourceStatus::ready;
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = SearchSourceStatus::allocationFailure;
    } catch (...) {
        result.status = SearchSourceStatus::callbackFailure;
    }
    result.statistics = finishBuild(samples.get(), work, before, result.status);
    if (result.status == SearchSourceStatus::ready)
        result.samples = std::move(samples);
    return result;
}

GroundMovementViewBuild buildGroundMovementView(std::shared_ptr<const GroundSampleSet> samples,
                                                GroundStateSampler& bodySampler,
                                                std::span<const MovementChoice> choices,
                                                MovementBody body,
                                                GroundMovementLimits limits,
                                                SourceRevision revision,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& upstream,
                                                std::span<const MovementState> anchors) {
    GroundMovementViewBuild result{SearchSourceStatus::invalid, {}, {}};
    const auto before = work.used();
    std::unique_ptr<Source<MovementSource>> source;
    try {
        require(bool(samples), SearchSourceStatus::invalid);
        require(samples->current(), SearchSourceStatus::stale);
        require(samples->states.size() <= limits.maximumStates, SearchSourceStatus::stateLimit);
        const auto maximumAnchors = limits.maximumStates - samples->states.size();
        source = std::make_unique<Source<MovementSource>>(
            samples->mesh, bodySampler, body, limits, revision, upstream, samples);
        const auto maximumDistance = appendChoices(*source, choices, work);
        appendAnchors(*source, anchors, maximumAnchors, work);
        finalizeSource(*source, maximumDistance, work);
        result.status = SearchSourceStatus::ready;
    } catch (const Failure& failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status = SearchSourceStatus::allocationFailure;
    } catch (...) {
        result.status = SearchSourceStatus::callbackFailure;
    }
    result.statistics = finishBuild(source.get(), work, before, result.status);
    if (result.status == SearchSourceStatus::ready)
        result.source = std::move(source);
    return result;
}
} // namespace rgn
