#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/navigation_query_policy.h>
#include <rgn/planning/core/path_composer.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/core/query_waypoint_proposals.h>
#include <rgn/planning/core/query_waypoint_route.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <new>
#include <optional>
#include <utility>

namespace rgn::query_detail {
namespace {
struct Refusal {
    PathStatus status;
};
void check(const QueryControl& execution) {
    const auto status = interruptionStatus(execution);
    if (status != PathStatus::success)
        throw Refusal{status};
}
class Admission {
public:
    explicit Admission(const RetainedMemoryBudget* budget) : budget_(budget) {}
    void resize(std::size_t bytes) {
        if (!budget_)
            return;
        if (!lease_)
            lease_ = budget_->reserve(bytes);
        else if (!lease_->resize(bytes))
            throw Refusal{PathStatus::budgetExceeded};
        if (!lease_)
            throw Refusal{PathStatus::budgetExceeded};
    }

private:
    const RetainedMemoryBudget* budget_;
    std::optional<RetainedMemoryBudget::Reservation> lease_;
};
std::size_t sum(std::size_t a, std::size_t b) {
    if (b > std::numeric_limits<std::size_t>::max() - a)
        throw Refusal{PathStatus::budgetExceeded};
    return a + b;
}
template <class T>
void charge(std::size_t& bytes, std::size_t count) {
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(T))
        throw Refusal{PathStatus::budgetExceeded};
    bytes = sum(bytes, count * sizeof(T));
}
struct Capacity {
    std::size_t points{}, corridor{}, volumes{}, portals{}, topology{}, actions{};
    void add(const Path& path, bool joined) {
        points = sum(points, path.points.size() - (joined ? 1U : 0U));
        corridor = sum(corridor, path.corridor.size());
        volumes = sum(volumes,
                      sum(path.volumeRevisions.size(),
                          path.volumeRevisions.empty() && path.volumeRevision ? 1U : 0U));
        portals = sum(portals, path.portalTraversals.size());
        topology = sum(topology, path.topology.size());
        actions = sum(actions, path.discontinuities.size());
    }
    [[nodiscard]] std::size_t bytes() const {
        std::size_t result{};
        charge<PathPoint>(result, points);
        charge<NavigationPathCorridorSample>(result, corridor);
        charge<PathVolumeRevision>(result, volumes);
        charge<PathPortalTraversal>(result, portals);
        charge<NavigationCorridorSpan>(result, topology);
        charge<NavigationPathDiscontinuity>(result, actions);
        return result;
    }
    void reserve(Path& path) const {
        path.points.reserve(points);
        path.corridor.reserve(corridor);
        path.volumeRevisions.reserve(volumes);
        path.portalTraversals.reserve(portals);
        path.topology.reserve(topology);
        path.discontinuities.reserve(actions);
    }
};
void inspect(const Path& path,
             Capacity& capacity,
             std::size_t& cells,
             const WaypointRouteLimits& limits,
             bool joined) {
    if (path.points.empty() || !validPathDiscontinuities(path)
        || !path.referenceFrameRevisions.empty() || !std::isfinite(path.cost) || path.cost < 0)
        throw Refusal{PathStatus::invalidRequest};
    for (const auto& point : path.points)
        if (point.referenceFrame || !point.position.finite())
            throw Refusal{PathStatus::invalidRequest};
    capacity.add(path, joined);
    for (const auto& span : path.topology)
        cells = sum(cells, span.geometry.cells().size());
    if (capacity.points > limits.maximumPoints || cells > limits.maximumCells)
        throw Refusal{PathStatus::budgetExceeded};
}
struct Candidate {
    PathResult result;
    Admission retained;
    explicit Candidate(const RetainedMemoryBudget* memory) : retained(memory) {}
};
Candidate compose(const QueryWaypointProposal& proposal,
                  Vec3 start,
                  Vec3 goal,
                  const WaypointSubquery& query,
                  WaypointRouteLimits limits,
                  const QueryControl& execution) {
    std::array<PathResult, 3> legs;
    std::array<Admission, 3> leases{
        Admission(limits.memory), Admission(limits.memory), Admission(limits.memory)};
    const std::array targets{proposal.via[0], proposal.via[1], goal};
    Capacity capacity;
    std::size_t cells{};
    auto from = start;
    for (std::size_t i = 0; i < legs.size(); ++i) {
        check(execution);
        legs[i] = query.find(from, targets[i]);
        if (legs[i].status != PathStatus::success) {
            Candidate failure(limits.memory);
            failure.result.status =
                legs[i].status == PathStatus::partial ? PathStatus::noPath : legs[i].status;
            return failure;
        }
        inspect(legs[i].path, capacity, cells, limits, i != 0);
        if (i
            && (legs[i].path.points.front().position != from
                || legs[i].path.points.front().volume != legs[i - 1].path.points.back().volume))
            throw Refusal{PathStatus::noPath};
        leases[i].resize(pathDynamicStorageBytes(legs[i].path));
        from = legs[i].path.points.back().position;
    }
    Candidate candidate(limits.memory);
    candidate.retained.resize(capacity.bytes());
    capacity.reserve(candidate.result.path);
    for (const auto& leg : legs)
        if (!detail::PathComposer::appendSegment(candidate.result.path, leg.path))
            throw Refusal{PathStatus::invalidRequest};
    if (!std::isfinite(candidate.result.path.cost))
        throw Refusal{PathStatus::budgetExceeded};
    // Transfer the shared snapshot charge before retiring leg owners. Requested
    // composition payload was admitted before reserve/append; allocator metadata
    // and provider result construction remain separate contracts. No next query
    // runs while a retained candidate is uncharged.
    candidate.retained.resize(pathDynamicStorageBytes(candidate.result.path));
    candidate.result.status = PathStatus::success;
    check(execution);
    return candidate;
}
// A mismatched projected join rejects this finite proposal, not later proposals.
// Resource/control/publication failures still abort the entire composition.
Candidate tryCompose(const QueryWaypointProposal& proposal,
                     Vec3 start,
                     Vec3 goal,
                     const WaypointSubquery& query,
                     WaypointRouteLimits limits,
                     const QueryControl& execution) {
    try {
        return compose(proposal, start, goal, query, limits, execution);
    } catch (const Refusal& failure) {
        if (failure.status != PathStatus::noPath)
            throw;
        Candidate rejected(limits.memory);
        rejected.result.status = PathStatus::noPath;
        return rejected;
    }
}
} // namespace
PathResult planWaypointRoute(const QueryWaypointProposals& source,
                             QueryPolicyContext context,
                             Vec3 start,
                             Vec3 goal,
                             const WaypointSubquery& query,
                             WaypointRouteLimits limits,
                             const QueryControl& execution) try {
    if (context.referenceFrame || context.frameRevision || !limits.maximumPoints
        || !limits.maximumCells)
        return {PathStatus::invalidRequest, {}, "unsupported waypoint composition scope"};
    Candidate best(limits.memory);
    best.result.status = PathStatus::noPath;
    // K finite proposals, at most three existing native queries each. Metadata is
    // O(K); queries retain their own solver/geometry costs. For P output records
    // and G shared geometry records per proposal, composition is O(K*(P+G)) time
    // and O(P+G) peak scratch, including overlap with the current best. No graph
    // search is copied and no per-proposal work/memory ceiling is reset here.
    for (std::size_t i = 0; i < source.size(); ++i) {
        check(execution);
        const auto proposal = source.proposal(context, i);
        if (!proposal)
            continue;
        auto candidate = tryCompose(*proposal, start, goal, query, limits, execution);
        if (candidate.result.status == PathStatus::noPath)
            continue;
        if (candidate.result.status != PathStatus::success)
            return std::move(candidate.result);
        if (!best.result || candidate.result.path.cost < best.result.path.cost)
            best = std::move(candidate);
    }
    check(execution);
    return std::move(best.result);
} catch (const Refusal& failure) {
    return {failure.status, {}, "waypoint composition refused"};
} catch (const std::bad_alloc&) {
    return {PathStatus::budgetExceeded, {}, "waypoint composition memory denied"};
}
} // namespace rgn::query_detail
