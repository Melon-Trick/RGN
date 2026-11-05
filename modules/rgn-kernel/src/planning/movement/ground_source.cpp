// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/ground_movement.h>
#include "../../support/quota_resource.h"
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
class Source final : public GroundMovementSource {
public:
    Source(const GroundMesh& mesh,
           GroundStateSampler& sampler,
           MovementBody body,
           GroundMovementLimits limits,
           SourceRevision revision,
           std::pmr::memory_resource& upstream)
        : mesh_(mesh), sampler_(sampler), body_(body), limits_(limits), revision_(revision),
          meshRevision_(mesh.revision()), samplerRevision_(sampler.revision()),
          memory(limits.maximumBytes, upstream), nodes(&memory), choices(&memory) {}
    bool current() const noexcept {
        return mesh_.revision() == meshRevision_ && sampler_.revision() == samplerRevision_;
    }
    SourceRevision revision() const noexcept override {
        return current() ? revision_ : SourceRevision{revision_.identity, revision_.revision ^ 1};
    }
    std::span<const MovementState> states() const noexcept override {
        return nodes;
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        if (!current())
            return {SearchSourceStatus::stale, {}};
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (id.value >= nodes.size())
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, nodes[static_cast<std::size_t>(id.value)]};
    }
    SearchPresence presence(SearchState id, WorkContext& context) override {
        if (!current())
            return {SearchSourceStatus::stale, false};
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, false};
        return {SearchSourceStatus::ready, id.value < nodes.size()};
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
        if (id.value >= nodes.size())
            return SearchSourceStatus::invalid;
        // N states, C flattened model/duration options: O(N*C) worst-case time,
        // O(1) auxiliary/retained edge storage per direction, excluding model,
        // validation, sink, allocation and reclamation costs. Static states and
        // choices occupy O(N+C) shared retained storage, NOT O(N*N*C) edges.
        // This is a bounded exhaustive baseline, no measured speedup claim.
        for (std::size_t target = 0; target < nodes.size(); ++target) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            if (target == id.value)
                continue;
            const auto distance = (nodes[target].position - nodes[id.value].position).length();
            if (!std::isfinite(distance))
                return SearchSourceStatus::numericRange;
            for (std::size_t option = 0; option < choices.size(); ++option) {
                if (!context.work.consume(1))
                    return SearchSourceStatus::workLimit;
                if (distance > choices[option].distance)
                    continue;
                const auto from = incoming ? target : id.value, to = incoming ? id.value : target;
                const SearchAction action{(from * nodes.size() + to) * choices.size() + option};
                if (!sink.offer(transition(from, to, option, action)))
                    return SearchSourceStatus::invalid;
                if (!current())
                    return SearchSourceStatus::stale;
            }
        }
        return SearchSourceStatus::ready;
    }
    MovementLookup describe(SearchAction action, WorkContext& context) override {
        if (!current())
            return {SearchSourceStatus::stale, {}};
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit, {}};
        if (nodes.empty() || choices.empty())
            return {SearchSourceStatus::invalid, {}};
        const auto option = action.value % choices.size(), pair = action.value / choices.size();
        const auto from = pair / nodes.size(), target = pair % nodes.size();
        if (from >= nodes.size() || from == target)
            return {SearchSourceStatus::invalid, {}};
        const auto distance = (nodes[target].position - nodes[from].position).length();
        if (!std::isfinite(distance))
            return {SearchSourceStatus::numericRange, {}};
        if (distance > choices[option].distance)
            return {SearchSourceStatus::invalid, {}};
        return {SearchSourceStatus::ready, transition(from, target, option, action)};
    }
    GroundMovementStatistics statistics(std::uint64_t work) const noexcept {
        return {
            work, nodes.size(), choices.size(), memory.resident(), memory.peak(), sizeof(Source)};
    }
    std::size_t maximumStates() const noexcept {
        return limits_.maximumStates;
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
                {nodes[from], nodes[target], body_, choices[option].duration}};
    }
    const GroundMesh& mesh_;
    GroundStateSampler& sampler_;
    MovementBody body_;
    GroundMovementLimits limits_;
    SourceRevision revision_, meshRevision_, samplerRevision_;

public:
    detail::QuotaResource memory;
    std::pmr::vector<MovementState> nodes;
    std::pmr::vector<Choice> choices;
};
class StateSink final : public GroundStateSink {
public:
    StateSink(Source& source, Vec3 point, double distance, WorkBudget& work)
        : source_(source), point_(point), distance_(distance), work_(work) {}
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
        if (source_.nodes.size() >= source_.maximumStates())
            return fail(SearchSourceStatus::stateLimit);
        source_.nodes.push_back(state);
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
    Source& source_;
    Vec3 point_;
    double distance_;
    WorkBudget& work_;
    SearchSourceStatus status_{SearchSourceStatus::ready};
};
void healthy(const Source& source, const WorkBudget& work) {
    require(!work.exhausted(), SearchSourceStatus::workLimit);
    require(!source.memory.exhausted(), SearchSourceStatus::memoryLimit);
    require(!source.memory.allocationFailed(), SearchSourceStatus::allocationFailure);
    require(source.current(), SearchSourceStatus::stale);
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
    std::unique_ptr<Source> source;
    try {
        require(std::isfinite(settings.edgeSpacing) && settings.edgeSpacing > 0
                    && std::isfinite(settings.maximumProjectionDistance)
                    && settings.maximumProjectionDistance >= 0,
                SearchSourceStatus::invalid);
        source = std::make_unique<Source>(mesh, sampler, body, limits, revision, upstream);
        const auto charge = [&]() { require(work.consume(1), SearchSourceStatus::workLimit); };
        for (const auto& choice : choices) {
            charge();
            require(bool(choice.model) && std::isfinite(choice.maximumDistance)
                        && choice.maximumDistance >= 0 && !choice.durations.empty(),
                    SearchSourceStatus::invalid);
            for (const auto duration : choice.durations) {
                charge();
                require(std::isfinite(duration) && duration > 0, SearchSourceStatus::invalid);
                source->choices.push_back({choice.model, choice.maximumDistance, duration});
            }
        }
        // H host anchors add O(H) time/storage, under the SAME state/byte/work
        // quotas as geometry sampling. Exact states are retained; this neither
        // certifies reachability nor constructs a special edge or endpoint snap.
        for (const auto& anchor : anchors) {
            healthy(*source, work);
            StateSink sink(*source, anchor.position, 0, work);
            const auto accepted = sink.offer(anchor);
            require(accepted, sink.status());
        }
        const auto polygons = mesh.polygons();
        const auto corners = mesh.corners();
        const auto vertices = mesh.vertices();
        require(polygons.size() <= std::numeric_limits<std::uint32_t>::max(),
                SearchSourceStatus::numericRange);
        // Scratch is distinct from retained node/option vectors but shares the
        // same construction byte cap. Standard arena cleanup handles callbacks
        // throwing after allocating; release at every completed sample.
        std::pmr::monotonic_buffer_resource scratch(&source->memory);
        WorkContext context{work, scratch};
        const auto sample = [&](std::uint32_t polygon, Vec3 point) {
            charge();
            healthy(*source, work);
            const auto world = mesh.frame().toWorld(point);
            require(bool(world), SearchSourceStatus::numericRange);
            StateSink sink(*source, *world, settings.maximumProjectionDistance, work);
            const auto status = sampler.sample(mesh, polygon, point, sink, context);
            healthy(*source, work);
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
                const auto b =
                    corners[polygon.firstCorner + (edge + 1) % polygon.cornerCount].vertex;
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
                        vertices[a]
                        + delta * (static_cast<double>(step) / static_cast<double>(count));
                    require(point.finite(), SearchSourceStatus::numericRange);
                    sample(static_cast<std::uint32_t>(index), point);
                }
            }
        }
        // Action IDs encode (from,target,option), including sparse unused pairs.
        // Refuse overflow rather than alias states/actions. Integer identities
        // are structural, not a behavioral coordinate quantization.
        const auto n = static_cast<std::uint64_t>(source->nodes.size()),
                   c = static_cast<std::uint64_t>(source->choices.size());
        const auto maximum = std::numeric_limits<std::uint64_t>::max();
        require(n == 0 || n <= maximum / n, SearchSourceStatus::numericRange);
        require(c == 0 || n * n <= maximum / c, SearchSourceStatus::numericRange);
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
    if (source) {
        try {
            healthy(*source, work);
        } catch (const Failure& failure) {
            result.status = failure.status;
        }
        result.statistics = source->statistics(work.used() - before);
    } else
        result.statistics.work = work.used() - before;
    if (result.status == SearchSourceStatus::ready)
        result.source = std::move(source);
    else {
        result.statistics.residentBytes = 0;
        result.statistics.controlBytes = 0;
    }
    return result;
}
} // namespace rgn
