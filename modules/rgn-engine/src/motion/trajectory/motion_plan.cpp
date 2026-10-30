#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/trajectory/ground_trajectory_constraint.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/motion/trajectory/motion_route_layout.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "rgn/motion/trajectory/smoothing_settings.h"

namespace rgn {

struct MotionPlan::Implementation {
    // Destroy admission after all locally owned buffers; copies and exported leaves share this
    // owner.
    mutable RetainedMemoryBudget::Reservation retention;
    Path discrete;
    std::optional<NavigationTrajectory> curve;
    std::shared_ptr<const TrajectoryConstraint> constraint;
    float clearanceRadius{};
    MotionPlanStatus status{MotionPlanStatus::invalid};
    std::optional<NavigationTrajectoryBuildStatus> fittingStatus;
    std::optional<TrajectoryConstraintStamp> constraintStamp;
    std::vector<MotionPlan> segments;
    std::vector<DomainSegment> ranges;
    std::vector<TransitionTraversal> departures;

    static std::shared_ptr<Implementation>
    capture(Path path, const std::shared_ptr<RetainedMemoryBudget>& budget) {
        RetainedMemoryBudget::Reservation admission;
        if (budget) {
            const auto bytes = pathOwnedStorageBytes(path);
            if (bytes > std::numeric_limits<std::size_t>::max() - sizeof(Implementation))
                throw foundation_detail::MemoryBudgetExceeded{};
            auto lease = budget->reserve(sizeof(Implementation) + bytes);
            if (!lease)
                throw foundation_detail::MemoryBudgetExceeded{};
            admission = std::move(*lease);
        }
        auto data = std::make_shared<Implementation>();
        data->retention = std::move(admission);
        data->discrete = std::move(path);
        return data;
    }
    static std::shared_ptr<Implementation> admissionFailure() {
        auto data = std::make_shared<Implementation>();
        data->status = MotionPlanStatus::budgetExceeded;
        return data;
    }
};

bool MotionPlanSettings::valid() const noexcept {
    return fitting.valid() && smoothing.valid() && routing.valid() && maximumSteeringRefinements > 0
           && std::isfinite(maximumSurfaceDeviation) && maximumSurfaceDeviation >= 0.0F
           && maximumCorridorTriangles > 0;
}

MotionPlan MotionPlan::buildConstrained(Path path,
                                        std::shared_ptr<const TrajectoryConstraint> constraint,
                                        float agentRadius,
                                        const MotionPlanSettings& settings) {
    return buildConstrained(std::move(path), std::move(constraint), agentRadius, settings, {});
}

MotionPlan MotionPlan::buildConstrained(
    Path path,
    std::shared_ptr<const TrajectoryConstraint> constraint,
    float agentRadius,
    const MotionPlanSettings& settings,
    std::shared_ptr<RetainedMemoryBudget>
        constructionBudget) try { // NOLINT(performance-unnecessary-value-param):
                                  // pins ownership across host callbacks.
    // The value parameter pins this ledger even when reclaim/geometry callbacks reseat the
    // caller's handle. O(1) added ownership/storage; contention and destruction cost separately.
    if (path.empty() || !settings.valid() || !std::isfinite(agentRadius) || agentRadius < 0.0F
        || std::ranges::any_of(
            path.points, [](const auto& point) { return !point.position.finite(); })
        || !validPathDiscontinuities(path))
        return {};
    // Admit owned input before the fitter copies it, preserving the real overlap. P source
    // elements (points/metadata), S samples and K fitting work retain O(P+S+K) time and
    // O(P+S+scratch) storage. The admission adds O(1) capacity/overflow bookkeeping over
    // Path's fixed container set; allocations, host callbacks, reclamation, counter contention
    // and destruction keep separate costs. This is a memory bound, not a CPU optimization.
    auto data = Implementation::capture(std::move(path), constructionBudget);
    data->status = MotionPlanStatus::missingCorridor;
    MotionPlan result;
    result.implementation_ = data;
    const auto& source = data->discrete;
    if (!source.discontinuities.empty() || !source.portalTraversals.empty()) {
        data->status = MotionPlanStatus::requiresActionSplit;
        return result;
    }
    if (!constraint)
        return result;
    const auto stamp = constraint->stamp();
    if (!stamp.domain.valid() || stamp.source == 0 || !source.referenceFrameRevisions.empty()
        || std::ranges::any_of(source.points,
                               [](const auto& point) { return point.referenceFrame != 0; })) {
        data->status = MotionPlanStatus::invalidCorridor;
        return result;
    }
    auto fitting = settings.fitting;
    fitting.agentRadius += agentRadius;
    if (!fitting.valid()) {
        data->status = MotionPlanStatus::incompatibleBody;
        return result;
    }
    data->constraint = std::move(constraint);
    data->clearanceRadius = fitting.agentRadius;
    data->constraintStamp = stamp;
    if (!settings.smoothing.strategy && settings.smoothing.mode == SmoothingMode::linear) {
        data->status = MotionPlanStatus::discrete;
        return result;
    }
    auto built = NavigationTrajectory::build(
        source, *data->constraint, fitting, settings.smoothing, constructionBudget);
    data->fittingStatus = built.status;
    if (data->constraint->stamp() != stamp) {
        data->status = MotionPlanStatus::invalidCorridor;
        data->constraint.reset();
        data->constraintStamp.reset();
        return result;
    }
    if (!built || !built.trajectory->valid()) {
        data->status = MotionPlanStatus::fittingFailed;
        return result;
    }
    data->curve = std::move(built.trajectory);
    data->status = MotionPlanStatus::certifiedProvider;
    data->discrete = {};
    // The fitter now owns its separately charged source. Release the destroyed duplicate's
    // charge only after its buffers die; O(1) ledger bookkeeping, with Path teardown separate.
    if (constructionBudget)
        static_cast<void>(data->retention.resize(sizeof(Implementation)));
    return result;
} catch (const foundation_detail::MemoryBudgetExceeded&) {
    if (!constructionBudget)
        throw; // The ordinary entry must preserve a host callback's original allocation refusal.
    MotionPlan result;
    result.implementation_ = Implementation::admissionFailure();
    return result;
}

MotionPlan MotionPlan::buildGround(Path path,
                                   float agentRadius,
                                   float agentHeight,
                                   const MotionPlanSettings& settings) {
    MotionPlan result;
    if (path.empty() || !settings.valid() || !std::isfinite(agentRadius) || agentRadius < 0.0F
        || !std::isfinite(agentHeight) || agentHeight < 0.0F
        || std::ranges::any_of(
            path.points, [](const auto& point) { return !point.position.finite(); })
        || !validPathDiscontinuities(path))
        return result;
    auto data = std::make_shared<Implementation>();
    data->discrete = std::move(path);
    data->status = MotionPlanStatus::missingCorridor;
    result.implementation_ = data;
    const Path& source = data->discrete;
    if (!source.discontinuities.empty()) {
        data->status = MotionPlanStatus::requiresActionSplit;
        return result;
    }
    if (source.topology.empty())
        return result;
    if (!source.referenceFrameRevisions.empty()
        || std::ranges::any_of(source.points,
                               [](const auto& point) { return point.referenceFrame != 0; })) {
        data->status = MotionPlanStatus::invalidCorridor;
        return result;
    }
    if (!source.portalTraversals.empty()) {
        data->status = MotionPlanStatus::requiresActionSplit;
        return result;
    }
    std::vector<NavigationCorridorView> views;
    views.reserve(source.topology.size());
    std::size_t previousEnd{};
    for (const auto& span : source.topology) {
        const auto& view = span.geometry;
        if (!view.snapshot || view.snapshot->domain != navigation_domains::ground)
            return result;
        if ((views.empty() ? span.firstPathPoint != 0
                           : !motion_detail::orderedSurfaceBoundary(previousEnd, span.firstPathPoint))
            || span.firstPathPoint > span.lastPathPoint
            || span.lastPathPoint >= source.points.size() || !view.valid()) {
            data->status = MotionPlanStatus::invalidCorridor;
            return result;
        }
        previousEnd = span.lastPathPoint;
        if (std::ranges::any_of(view.cells(), [](const auto& cell) { return cell.transition; })) {
            data->status = MotionPlanStatus::requiresActionSplit;
            return result;
        }
        if (view.snapshot->bakedAgentHeight <= 0.0F || agentRadius > view.snapshot->bakedAgentRadius
            || agentHeight > view.snapshot->bakedAgentHeight) {
            data->status = MotionPlanStatus::incompatibleBody;
            return result;
        }
        views.push_back(view);
    }
    if (previousEnd != source.points.size() - 1) {
        data->status = MotionPlanStatus::invalidCorridor;
        return result;
    }
    auto constraint = std::make_shared<GroundTrajectoryConstraint>(
        views, settings.maximumSurfaceDeviation, settings.maximumCorridorTriangles);
    if (!constraint->valid()) {
        data->status = MotionPlanStatus::invalidCorridor;
        return result;
    }
    // Separate provider projections may retain two distinct seam points. Their indices do not
    // establish support: certify each exposed chord against the SAME selected immutable union,
    // including extra clearance, even in linear mode. Never snap points or expand a surface.
    // For G such boundaries, T input triangles and P accepted union pairs this adds O(G*(T+P))
    // work, reusing the constraint's O(T+P) query scratch; O(1) retained/auxiliary bookkeeping.
    // Union construction/allocation/reclamation and later fitting keep their existing costs.
    for (std::size_t index = 1; index < source.topology.size(); ++index) {
        const auto last = source.topology[index - 1].lastPathPoint;
        const auto first = source.topology[index].firstPathPoint;
        if (first != last
            && !constraint->permitsSegment(source.points[last].position,
                                           source.points[first].position,
                                           settings.fitting.agentRadius)) {
            data->status = MotionPlanStatus::invalidCorridor;
            return result;
        }
    }
    // Body clearance/headroom was already baked. fitting.agentRadius is EXTRA inset for
    // the center curve, not a second erosion by the physical body radius.
    data->constraintStamp = constraint->stamp();
    // Keep support evidence even for a discrete fallback (including a one-point landing).
    // Fitting failure does not turn a host success into permission to resume on another floor.
    data->constraint = constraint;
    data->clearanceRadius = settings.fitting.agentRadius;
    if (!settings.smoothing.strategy && settings.smoothing.mode == SmoothingMode::linear) {
        data->status = MotionPlanStatus::discrete;
        return result;
    }
    auto built =
        NavigationTrajectory::build(source, *constraint, settings.fitting, settings.smoothing);
    data->fittingStatus = built.status;
    if (!built || !built.trajectory->valid()) {
        if (built.status == NavigationTrajectoryBuildStatus::success)
            data->fittingStatus = NavigationTrajectoryBuildStatus::invalidPath;
        data->status = MotionPlanStatus::fittingFailed;
        return result;
    }
    data->curve = std::move(built.trajectory);
    data->status = MotionPlanStatus::certifiedGround;
    // The curve already owns an exact copy, including every revision and topology span.
    data->discrete = {};
    return result;
}

MotionPlanStatus MotionPlan::status() const noexcept {
    if (implementation_ && implementation_->segments.size() == 1)
        return implementation_->segments.front().status();
    return implementation_ ? implementation_->status : MotionPlanStatus::invalid;
}

const Path& MotionPlan::path() const noexcept {
    static const Path empty;
    if (!implementation_)
        return empty;
    if (implementation_->segments.size() == 1)
        return implementation_->segments.front().path();
    return implementation_->curve ? implementation_->curve->sourcePath()
                                  : implementation_->discrete;
}

std::shared_ptr<const Path> MotionPlan::sharedPath() const noexcept {
    return implementation_ && !path().empty()
               ? std::shared_ptr<const Path>(implementation_, &path())
               : nullptr;
}

const NavigationTrajectory* MotionPlan::trajectory() const noexcept {
    if (implementation_ && implementation_->segments.size() == 1)
        return implementation_->segments.front().trajectory();
    return implementation_ && implementation_->curve ? &*implementation_->curve : nullptr;
}

float MotionPlan::clearanceRadius() const noexcept {
    if (implementation_ && implementation_->segments.size() == 1)
        return implementation_->segments.front().clearanceRadius();
    return implementation_ ? implementation_->clearanceRadius : 0.0F;
}

const TrajectoryConstraint* MotionPlan::constraint() const noexcept {
    if (implementation_ && implementation_->constraint)
        return implementation_->constraint.get();
    if (implementation_ && implementation_->segments.size() == 1)
        return implementation_->segments.front().constraint();
    return implementation_ ? implementation_->constraint.get() : nullptr;
}

std::shared_ptr<const TrajectoryConstraint>
motion_detail::MotionPlanSupportAccess::retain(const MotionPlan& plan) noexcept {
    const auto* leaf = &plan;
    while (leaf->implementation_ && !leaf->implementation_->constraint
           && leaf->implementation_->segments.size() == 1)
        leaf = &leaf->implementation_->segments.front();
    return leaf->implementation_ ? leaf->implementation_->constraint : nullptr;
}

std::optional<NavigationTrajectoryBuildStatus> MotionPlan::fittingStatus() const noexcept {
    if (implementation_ && implementation_->segments.size() == 1)
        return implementation_->segments.front().fittingStatus();
    return implementation_ ? implementation_->fittingStatus : std::nullopt;
}

std::optional<TrajectoryConstraintStamp> MotionPlan::constraintStamp() const noexcept {
    if (implementation_ && implementation_->constraint)
        return implementation_->constraintStamp;
    if (implementation_ && implementation_->segments.size() == 1)
        return implementation_->segments.front().constraintStamp();
    return implementation_ ? implementation_->constraintStamp : std::nullopt;
}

MotionPlan
motion_detail::MotionPlanSupportAccess::observe(const MotionPlan& source,
                                                std::shared_ptr<const TrajectoryConstraint> support,
                                                const RetainedMemoryBudget* budget) {
    if (source.segmentCount() != 1 || source.departure(0) || !source.constraint() || !support)
        return {};
    RetainedMemoryBudget::Reservation admission;
    if (budget) {
        auto reserved = budget->tryReserve(sizeof(MotionPlan::Implementation) + sizeof(MotionPlan));
        if (!reserved)
            throw foundation_detail::MemoryBudgetExceeded{};
        admission = std::move(*reserved);
    }
    auto data = std::make_shared<MotionPlan::Implementation>();
    data->retention = std::move(admission);
    data->segments.reserve(1);
    data->segments.push_back(source);
    data->status = MotionPlanStatus::composite;
    data->constraint = std::move(support);
    data->constraintStamp = source.constraintStamp();
    MotionPlan result;
    result.implementation_ = std::move(data);
    return result;
}

MotionPlan MotionPlan::buildRoute(const MultiDomainPathResult& route,
                                  float agentRadius,
                                  float agentHeight,
                                  const MotionPlanSettings& settings,
                                  const QueryControl& control,
                                  const ConstraintResolver& resolveConstraint,
                                  const std::shared_ptr<RetainedMemoryBudget>& retainedBudget) {
    // A host callback may release/reseat the caller's shared_ptr. Pin the selected
    // ledger once so this operation never switches to unbudgeted publication.
    // O(1) extra shared ownership/storage; reference-count operations, contention
    // and final owner destruction have their own costs, with no CPU gain claimed.
    // NOLINTNEXTLINE(performance-unnecessary-copy-initialization): required ownership pin.
    const auto budget = retainedBudget;
    if (!route || route.segments.empty() || route.query.path.empty() || !settings.valid()
        || route.transitions.size() != route.segments.size() - 1
        || route.segments.front().firstPathPoint != 0
        || route.segments.back().lastPathPoint != route.query.path.points.size() - 1
        || std::ranges::any_of(route.query.path.points,
                               [](const auto& point) { return !point.position.finite(); }))
        return {};
    const auto interrupted = [&] {
        return control.cancellationRequested()
               || std::chrono::steady_clock::now() >= control.deadline;
    };
    if (interrupted())
        return {};
    // Validate all route boundaries before allocating/fitting. Uncovered connectors may only
    // exist between the two providers explicitly named by a transition, never by proximity.
    for (std::size_t index = 0; index < route.segments.size(); ++index) {
        const auto& span = route.segments[index];
        if (span.provider == 0 || !span.domain.valid() || span.firstPathPoint > span.lastPathPoint
            || span.lastPathPoint >= route.query.path.points.size())
            return {};
        if (index == route.transitions.size())
            continue;
        const auto& next = route.segments[index + 1];
        const auto& action = route.transitions[index];
        if (action.providerLink || action.fromProvider != span.provider
            || action.toProvider != next.provider || action.pathPointIndex < span.lastPathPoint
            || action.pathPointIndex > next.firstPathPoint || !action.constraint.valid()
            || !std::isfinite(action.traversalCost) || action.traversalCost < 0.0F)
            return {};
    }
    auto data = std::make_shared<Implementation>();
    data->segments.reserve(route.segments.size());
    const auto budgetFailure = [] {
        MotionPlan result;
        result.implementation_ = Implementation::admissionFailure();
        return result;
    };
    for (std::size_t providerIndex = 0; providerIndex < route.segments.size(); ++providerIndex) {
        if (interrupted())
            return {};
        const auto& span = route.segments[providerIndex];
        const auto localPath =
            extractPathRange(route.query.path, span.firstPathPoint, span.lastPathPoint);
        auto layout = motion_detail::providerExecutionSpans(localPath, span);
        if (!layout)
            return {};
        if (providerIndex < route.transitions.size())
            layout->back().departure = route.transitions[providerIndex];
        const auto buildRange = [&](std::size_t first, std::size_t last) {
            const auto start = (*layout)[first].range.firstPathPoint;
            auto path = extractPathRange(localPath,
                                         start - span.firstPathPoint,
                                         (*layout)[last].range.lastPathPoint - span.firstPathPoint);
            if ((*layout)[first].corridor) {
                path.topology.clear();
                for (std::size_t index = first; index <= last; ++index) {
                    const auto& execution = (*layout)[index];
                    path.topology.emplace_back(execution.range.firstPathPoint - start,
                                               execution.range.lastPathPoint - start,
                                               *execution.corridor);
                }
            }
            if (budget && !retainPathCorridors(path, *budget))
                return budgetFailure();
            if (span.domain == navigation_domains::ground)
                return buildGround(std::move(path), agentRadius, agentHeight, settings);
            auto constraint = resolveConstraint ? resolveConstraint(span.provider, path) : nullptr;
            // A provider may not substitute support from another navigation domain.
            if (constraint && constraint->stamp().domain != span.domain)
                constraint.reset();
            return buildConstrained(std::move(path), std::move(constraint), agentRadius, settings);
        };
        const auto appendRange = [&](std::size_t first, std::size_t last, MotionPlan leaf) {
            if (leaf.status() == MotionPlanStatus::invalid)
                return false;
            data->segments.push_back(std::move(leaf));
            auto range = (*layout)[first].range;
            range.lastPathPoint = (*layout)[last].range.lastPathPoint;
            data->ranges.push_back(range);
            if ((*layout)[last].departure)
                data->departures.push_back(*(*layout)[last].departure);
            return true;
        };
        for (std::size_t first = 0; first < layout->size();) {
            if (interrupted())
                return {};
            std::size_t last = first;
            bool hasConnector{};
            while (last + 1 < layout->size()) {
                const auto& current = (*layout)[last];
                const auto& next = (*layout)[last + 1];
                if (!current.corridor || !next.corridor || !current.departure
                    || current.departure->action.valid() || current.departure->providerLink
                    || current.departure->constraint.motion
                           != NavigationTransitionMotion::unconstrained
                    || !motion_detail::orderedSurfaceBoundary(current.range.lastPathPoint,
                                                               next.range.firstPathPoint))
                    break;
                hasConnector |= current.range.lastPathPoint != next.range.firstPathPoint;
                ++last;
            }
            auto combined = buildRange(first, last);
            if (combined.status() == MotionPlanStatus::budgetExceeded)
                return combined;
            if (first == last || combined.status() == MotionPlanStatus::certifiedGround
                || (hasConnector
                    && (combined.status() == MotionPlanStatus::discrete
                        || (combined.status() == MotionPlanStatus::fittingFailed
                            && combined.constraint())))) {
                // A rejected curve may still retain the complete validated surface union.
                // Preserve its explicit fittingFailed status and ordinary per-step support
                // checks as one leaf; never replace it with disconnected local fallbacks.
                if (!appendRange(first, last, std::move(combined)))
                    return {};
            } else {
                // Independent leaves would omit the exposed chord. A failed union cannot
                // authorize that transfer, even when each local surface is executable alone.
                if (hasConnector)
                    return {};
                // A storage seam is not a stopping point if its entire union is certified.
                // Otherwise preserve the original leaves/support: never relax geometry or budgets.
                // One combined attempt per maximal run avoids quadratic repeated suffix fitting.
                combined = {}; // Release the failed union before allocating the fallback leaves.
                for (std::size_t index = first; index <= last; ++index) {
                    if (interrupted())
                        return {};
                    auto local = buildRange(index, index);
                    if (local.status() == MotionPlanStatus::budgetExceeded)
                        return local;
                    if (!appendRange(index, index, std::move(local)))
                        return {};
                }
            }
            first = last + 1;
        }
    }
    if (interrupted())
        return {};
    if (data->segments.size() > 1) {
        data->discrete = route.query.path;
        if (budget && !retainPathCorridors(data->discrete, *budget))
            return budgetFailure();
    }
    data->status = MotionPlanStatus::composite;
    if (budget) {
        // Every leaf was built privately in this call. Admit before exposing any immutable owner.
        const auto admit = [&](const Implementation& owner) {
            std::size_t bytes = sizeof(Implementation) + pathOwnedStorageBytes(owner.discrete)
                                + (owner.curve ? owner.curve->ownedStorageBytes() : 0)
                                + owner.segments.capacity() * sizeof(MotionPlan)
                                + owner.ranges.capacity() * sizeof(DomainSegment)
                                + owner.departures.capacity() * sizeof(TransitionTraversal);
            for (const auto& departure : owner.departures)
                bytes += departure.constraint.guidePoints.capacity() * sizeof(Vec3);
            auto reservation = budget->reserve(bytes);
            if (!reservation)
                return false;
            owner.retention = std::move(*reservation);
            return true;
        };
        bool admitted = admit(*data);
        for (const auto& segment : data->segments) {
            if (!admitted)
                break;
            admitted = admit(*segment.implementation_);
        }
        if (!admitted) {
            // Roll back every successful partial reservation together with its private buffers.
            return budgetFailure();
        }
    }
    MotionPlan result;
    result.implementation_ = std::move(data);
    return result;
}

std::size_t MotionPlan::segmentCount() const noexcept {
    return !implementation_ || implementation_->status == MotionPlanStatus::budgetExceeded
               ? 0
               : std::max(std::size_t{1}, implementation_->segments.size());
}

std::optional<MotionPlan> MotionPlan::segment(std::size_t index) const noexcept {
    if (index >= segmentCount())
        return std::nullopt;
    return implementation_->segments.empty() || implementation_->constraint
               ? *this
               : implementation_->segments[index];
}

std::optional<DomainSegment> MotionPlan::segmentRange(std::size_t index) const noexcept {
    if (!implementation_ || index >= implementation_->ranges.size())
        return std::nullopt;
    return implementation_->ranges[index];
}

const TransitionTraversal* MotionPlan::departure(std::size_t index) const noexcept {
    return implementation_ && index < implementation_->departures.size()
               ? &implementation_->departures[index]
               : nullptr;
}

} // namespace rgn
