// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/orca_population.h"
#include "detail/trajectory_clearance.h"
#include "../detail/peer_query_bounds.h"
#include <rgn/support/quota_resource.h>
#include <rgn/movement/engagement.h>
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace rgn {
namespace {
using namespace avoidance_detail;
using Status = OrcaPopulationStatus;
using interval_detail::Interval;
using interval_detail::add;
using interval_detail::down;
using interval_detail::mul;
using interval_detail::up;
Interval point(double value) {
    return {value, value};
}
bool nonnegative(double value) {
    return std::isfinite(value) && value >= 0;
}
bool valid(SourceRevision value) {
    return value.identity != 0 && value.revision != 0;
}
bool sameObservation(const MovementObservation& a, const MovementObservation& b) {
    return a.time == b.time && a.body.value == b.body.value && a.source == b.source
           && a.version == b.version && a.state == b.state && a.owner == b.owner;
}
MovementStatus validateBranch(const MovementContingencyDescription& branch,
                              const MovementEngagement& engagement,
                              double duration) noexcept {
    if (!valid(branch.revision) || !nonnegative(branch.switchOffset)
        || !nonnegative(branch.coverage) || branch.switchOffset > branch.coverage)
        return MovementStatus::invalidInput;
    if (!sameObservation(engagement.observation(), branch.observation)
        || branch.receiptSequence != engagement.receiptSequence())
        return MovementStatus::stale;
    if (branch.coverage < duration || branch.switchOffset > duration)
        return MovementStatus::unsupported;
    return MovementStatus::ready;
}

// C ordered commitments, O(log(C+1)) charged comparisons and O(1) local
// storage. No per-actor hash table and no fallback on budget exhaustion.
template <class Entry>
std::optional<const Entry*>
observationAt(std::span<const Entry> entries, std::size_t index, WorkBudget& work) {
    std::size_t lo = 0, hi = entries.size();
    while (lo < hi) {
        if (!work.consume(1))
            return {};
        const auto middle = lo + (hi - lo) / 2;
        const auto key = entries[middle].neighborIndex;
        if (key == index)
            return &entries[middle];
        if (key < index)
            lo = middle + 1;
        else
            hi = middle;
    }
    return static_cast<const Entry*>(nullptr);
}

double distanceUpper(double a, double b) {
    return a == b ? 0 : up(std::abs(a - b));
}

std::optional<double> radiusUpper(const NeighborObservation& actor) {
    const auto center = actor.observation.state.position;
    const auto lo = actor.envelope.minimum(), hi = actor.envelope.maximum();
    return upperLength({std::max(distanceUpper(lo.x, center.x), distanceUpper(hi.x, center.x)),
                        std::max(distanceUpper(lo.y, center.y), distanceUpper(hi.y, center.y)),
                        std::max(distanceUpper(lo.z, center.z), distanceUpper(hi.z, center.z))});
}

double subtractionError(double rounded, double a, double b) {
    // Equal operands or subtraction with zero are exact. Otherwise one step
    // away from zero bounds the error. Adjacent magnitudes subtract exactly
    // under gradual underflow. Both directions of the pair get the same bound.
    if (a == b || a == 0 || b == 0)
        return 0;
    const auto magnitude = std::abs(rounded);
    return up(magnitude) - magnitude;
}

Interval combinedRadius(Vec3 a, Vec3 b, Vec3 displacement, double rA, double rB, double clearance) {
    const auto error = add(add(point(subtractionError(displacement.x, a.x, b.x)),
                               point(subtractionError(displacement.y, a.y, b.y))),
                           point(subtractionError(displacement.z, a.z, b.z)));
    // L1 bounds the Euclidean shift of the center. Expand the obstacle by the
    // same amount in both directions so reciprocal planes stay compatible.
    return add(add(add(point(rA), point(rB)), point(clearance)), error);
}

bool outOfReach(Vec3 displacement, Interval radius, Interval travel) {
    const auto reach = add(point(radius.hi), travel);
    const auto limit = mul(reach, reach);
    const auto distance = dotBounds(displacement, displacement);
    return limit.valid() && distance.valid() && distance.lo > limit.hi;
}

Status queryStatus(NeighborStatus status) {
    switch (status) {
        case NeighborStatus::missingCoverage:
            return Status::missingCoverage;
        case NeighborStatus::outputLimit:
            return Status::neighborLimit;
        case NeighborStatus::workLimit:
            return Status::workLimit;
        case NeighborStatus::numericRange:
            return Status::numericRange;
        default:
            return Status::invalidSource;
    }
}

Status constraintStatus(OrcaConstraintStatus status) {
    switch (status) {
        case OrcaConstraintStatus::workLimit:
            return Status::workLimit;
        case OrcaConstraintStatus::notSeparated:
            return Status::notSeparated;
        default:
            return Status::numericRange;
    }
}

Status projectionStatus(ProjectionStatus status) {
    switch (status) {
        case ProjectionStatus::workLimit:
            return Status::workLimit;
        case ProjectionStatus::noCandidate:
            return Status::noCandidate;
        default:
            return Status::numericRange;
    }
}
} // namespace

AvoidancePopulation::AvoidancePopulation(std::shared_ptr<const NeighborSource> source,
                                         const AvoidancePopulationSettings& settings) noexcept
    : source_(std::move(source)), settings_(settings) {}

AvoidancePopulationBuild AvoidancePopulation::prepare(std::shared_ptr<const NeighborSource> source,
                                                      const AvoidancePopulationSettings& settings,
                                                      WorkBudget& work) noexcept {
    if (!work.consume(1))
        return {NeighborStatus::workLimit, {}};
    if (!std::isfinite(settings.horizon) || settings.horizon <= 0
        || !nonnegative(settings.maximumActorSpeed) || !std::isfinite(settings.maximumActorRadius)
        || settings.maximumActorRadius <= 0 || !nonnegative(settings.clearance)
        || !settings.sideAxis.finite() || settings.sideAxis == Vec3{}
        || !nonnegative(settings.perpendicularTolerance) || !nonnegative(settings.normalInset)
        || !nonnegative(settings.maximumViolation))
        return {NeighborStatus::invalidSettings, {}};
    if (!source || source.use_count() == 0)
        return {NeighborStatus::invalidInput, {}};
    const auto& description = source->description();
    if (!valid(description.revision) || !valid(description.frame)
        || !std::isfinite(description.sampledAt) || !std::isfinite(description.validUntil)
        || description.sampledAt > description.validUntil)
        return {NeighborStatus::invalidInput, {}};
    if (!description.coverage)
        return {NeighborStatus::missingCoverage, {}};
    // N immutable observations checked once in O(N), no duplicated index or
    // radius table. Only the source handle and settings are retained, O(1).
    for (const auto& actor : source->observations()) {
        if (!work.consume(1))
            return {NeighborStatus::workLimit, {}};
        const auto& observed = actor.observation;
        if (!observed.body.value || observed.time != description.sampledAt
            || !observed.state.position.finite()
            || (actor.knowledge != NeighborKnowledge::positionOnly
                && actor.knowledge != NeighborKnowledge::linearVelocity)
            || (actor.knowledge == NeighborKnowledge::linearVelocity
                && !observed.state.velocity.finite())
            || (actor.reciprocalPolicy
                && (!valid(*actor.reciprocalPolicy)
                    || actor.knowledge != NeighborKnowledge::linearVelocity)))
            return {NeighborStatus::invalidInput, {}};
        const auto radius = radiusUpper(actor);
        if (!radius)
            return {NeighborStatus::numericRange, {}};
        if (*radius <= 0 || *radius > settings.maximumActorRadius)
            return {NeighborStatus::invalidSettings, {}};
    }
    return {NeighborStatus::ready, AvoidancePopulation{std::move(source), settings}};
}

namespace avoidance_detail {
MovementStatus matchAvoidanceObservation(const AvoidancePhaseInput& input,
                                         SourceRevision frame,
                                         const MovementObservation& observation) noexcept {
    const auto* source = input.population.source();
    if (!source || source->description().frame != frame
        || input.selfIndex >= source->observations().size())
        return MovementStatus::invalidInput;
    const auto& snapshot = source->observations()[input.selfIndex].observation;
    if (!sameObservation(snapshot, observation))
        return MovementStatus::stale;
    return MovementStatus::ready;
}

MovementStatus validateAvoidanceCommitments(const AvoidancePhaseInput& input,
                                            double duration,
                                            WorkBudget& work) noexcept {
    if (input.commitments.empty())
        return MovementStatus::ready;
    const auto* source = input.population.source();
    if (!source || !std::isfinite(duration) || duration <= 0)
        return MovementStatus::invalidInput;
    const auto observations = source->observations();
    std::optional<std::size_t> previous;
    for (const auto& entry : input.commitments) {
        if (!work.consume(1))
            return MovementStatus::workLimit;
        const auto index = entry.neighborIndex;
        if (index >= observations.size() || index == input.selfIndex
            || (previous && index <= *previous) || !nonnegative(entry.trackingError))
            return MovementStatus::invalidInput;
        const auto& actor = observations[index];
        if (actor.knowledge != NeighborKnowledge::linearVelocity
            || !sameObservation(actor.observation, entry.engagement.observation()))
            return MovementStatus::stale;
        if (duration > entry.engagement.remaining())
            return MovementStatus::unsupported;
        if (entry.contingency && entry.window)
            return MovementStatus::invalidInput;
        if (entry.contingency) {
            const auto status =
                validateBranch(entry.contingency->description(), entry.engagement, duration);
            if (status != MovementStatus::ready)
                return status;
        }
        if (entry.window) {
            const auto revision = entry.window->revision();
            const auto count = entry.window->size();
            if (!valid(revision) || count == 0)
                return MovementStatus::invalidInput;
            double previousOffset = -1;
            // Validate A branches once per admission pass in O(A) work and
            // O(1) scratch. The host retains the immutable branch storage.
            for (std::size_t i = 0; i < count; ++i) {
                if (!work.consume(1))
                    return MovementStatus::workLimit;
                const auto& branch = entry.window->branch(i).description();
                if (const auto status = validateBranch(branch, entry.engagement, duration);
                    status != MovementStatus::ready)
                    return status;
                if (branch.revision == revision || branch.switchOffset <= previousOffset)
                    return MovementStatus::invalidInput;
                const auto time = branch.observation.time + branch.switchOffset;
                if (!std::isfinite(time) || time - branch.observation.time != branch.switchOffset)
                    return MovementStatus::numericRange;
                previousOffset = branch.switchOffset;
            }
            if (entry.window->revision() != revision || entry.window->size() != count)
                return MovementStatus::stale;
        }
        previous = index;
    }
    return MovementStatus::ready;
}

OrcaConstraints constrainOrca(const AvoidancePopulation& population,
                              const OrcaProposalRequest& request,
                              std::span<std::size_t> neighbors,
                              std::span<VelocityPlane> planes,
                              WorkBudget& work,
                              std::span<const AvoidanceCommitment> verifiedCommitments) noexcept {
    const auto* source = population.source();
    const auto& settings = population.settings();
    const auto before = work.used();
    OrcaProposalStatistics statistics;
    const auto finish = [&](Status status, double speed = 0, double allowance = 0) {
        statistics.work = work.used() - before;
        return OrcaConstraints{status, speed, allowance, statistics};
    };
    if (!work.consume(1))
        return finish(Status::workLimit);
    if (!source)
        return finish(Status::invalidSource);
    if (!request.preferred.finite() || !nonnegative(request.maximumSpeed)
        || request.maximumSpeed > settings.maximumActorSpeed || !std::isfinite(request.sampledAt))
        return finish(Status::invalidInput);
    const auto& description = source->description();
    if (request.population != description.revision || request.sampledAt != description.sampledAt)
        return finish(Status::stale);
    if (request.frame != description.frame)
        return finish(Status::incompatibleFrame);
    const auto observed = source->observations();
    if (request.selfIndex >= observed.size())
        return finish(Status::invalidInput);
    const auto& self = observed[request.selfIndex];
    if (self.knowledge != NeighborKnowledge::linearVelocity)
        return finish(Status::invalidInput);
    if (request.reciprocalPolicy && self.reciprocalPolicy != request.reciprocalPolicy)
        return finish(Status::incompatiblePolicy);

    if (!work.consume(1))
        return finish(Status::workLimit);
    const auto center = self.observation.state.position;
    const auto radius = radiusUpper(self);
    const auto travel = mul(point(settings.horizon),
                            add(point(request.maximumSpeed), point(settings.maximumActorSpeed)));
    const auto bounds =
        radius ? motion_detail::peerQueryBounds(center, center, *radius, travel, settings)
               : std::nullopt;
    if (!bounds)
        return finish(Status::numericRange);
    const auto workspace = neighbors.first(std::min(neighbors.size(), planes.size()));
    const auto found = source->query(
        {request.population, request.frame, request.sampledAt, *bounds, self.observation.body},
        workspace,
        work);
    statistics.query = found.statistics;
    statistics.requiredNeighbors =
        found.status == NeighborStatus::ready ? found.count : found.requiredCount;
    if (work.exhausted())
        return finish(Status::workLimit);
    if (found.status != NeighborStatus::ready)
        return finish(queryStatus(found.status));
    if (found.count > workspace.size())
        return finish(Status::invalidSource);

    // K query matches, with one constant-size geometry calculation per match.
    // O(K) scratch provided by the caller and O(1) local/retained space. Index
    // traversal and the deterministic O(K^3) worst-case projection cost extra.
    const auto allowance = std::min(request.maximumSpeed, settings.maximumViolation);
    for (const auto index : workspace.first(found.count)) {
        if (!work.consume(1))
            return finish(Status::workLimit);
        if (index >= observed.size() || index == request.selfIndex)
            return finish(Status::invalidSource);
        const auto commitment = observationAt(verifiedCommitments, index, work);
        if (!commitment)
            return finish(Status::workLimit);
        // The phase verifier handles this peer's actual time-varying bounds.
        if (*commitment)
            continue;
        const auto& other = observed[index];
        const auto otherCenter = other.observation.state.position;
        const auto displacement = otherCenter - center;
        const auto otherRadius = radiusUpper(other);
        if (!otherRadius || !displacement.finite())
            return finish(Status::numericRange);
        const auto sum = combinedRadius(
            center, otherCenter, displacement, *radius, *otherRadius, settings.clearance);
        if (!sum.valid())
            return finish(Status::numericRange);
        if (outOfReach(displacement, sum, travel))
            continue;
        const bool reciprocal =
            request.reciprocalPolicy && other.reciprocalPolicy == request.reciprocalPolicy;
        const auto plane = makeOrcaConstraint(
            {displacement,
             self.observation.state.velocity,
             reciprocal ? other.observation.state.velocity : Vec3{},
             sum.hi,
             settings.horizon,
             settings.sideAxis,
             settings.perpendicularTolerance,
             settings.normalInset,
             allowance,
             reciprocal ? OrcaResponsibility::reciprocal : OrcaResponsibility::full,
             reciprocal ? 0 : settings.maximumActorSpeed},
            work);
        if (!plane.plane)
            return finish(constraintStatus(plane.status));
        planes[statistics.constraints++] = *plane.plane;
    }
    // Reserve the speed allowance as well as the coefficient allowance. For a
    // zero cap, allowance and the projected speed both stay exactly zero.
    const auto cap = allowance > 0 && allowance < request.maximumSpeed
                         ? down(request.maximumSpeed - allowance)
                         : request.maximumSpeed - allowance;
    return finish(Status::ready, cap, allowance);
}

OrcaProposal projectOrca(const OrcaConstraints& constraints,
                         std::span<const VelocityPlane> planes,
                         Vec3 preferred,
                         WorkBudget& work,
                         const std::optional<AvoidanceVelocityPlane>& velocityPlane,
                         const std::optional<VelocityReach>& reach) noexcept {
    auto statistics = constraints.statistics;
    if (constraints.status != Status::ready)
        return {constraints.status, {}, statistics};
    if (statistics.constraints > planes.size())
        return {Status::invalidInput, {}, statistics};
    const auto result = projectVelocity({planes.first(statistics.constraints),
                                         preferred,
                                         constraints.maximumSpeed,
                                         constraints.allowance,
                                         planes.size(),
                                         velocityPlane,
                                         reach},
                                        work);
    statistics.work += result.statistics.work;
    return {result.velocity ? Status::ready : projectionStatus(result.status),
            result.velocity,
            statistics};
}

template <class Member>
MovementBodyCheck verifyAvoidanceSweep(const AvoidancePopulation& population,
                                       const OrcaPhaseCheck& check,
                                       const MovementObservation& observation,
                                       const MovementCandidate* candidate,
                                       MovementTrajectory& trajectory,
                                       std::span<std::size_t> neighbors,
                                       WorkContext& context,
                                       std::span<const AvoidanceCommitment> commitments,
                                       std::span<const Member> group,
                                       CoordinationProofWork* measured = nullptr) {
    const auto* source = population.source();
    const auto& settings = population.settings();
    const auto finish = [&](MovementStatus status,
                            MovementRefusal refusal = MovementRefusal::none) {
        return MovementBodyCheck{status,
                                 refusal,
                                 MovementCoverage::wholeMovement,
                                 candidate ? candidate->sourceRevision() : observation.source};
    };
    if (!context.work.consume(1))
        return finish(MovementStatus::workLimit);
    if (!source || !nonnegative(check.trackingError))
        return finish(MovementStatus::invalidInput);
    const auto& description = source->description();
    if (description.revision != check.population
        || (candidate && candidate->sourceRevision() != observation.source))
        return finish(MovementStatus::stale);
    const auto observed = source->observations();
    const auto duration = trajectory.duration();
    if (!std::isfinite(duration) || duration <= 0
        || (candidate
            && (candidate->request().body.value != observation.body.value
                || candidate->request().initial != observation.state
                || duration != candidate->request().duration)))
        return finish(MovementStatus::invalidInput);
    if (const auto status =
            matchAvoidanceObservation({population, check.selfIndex}, check.frame, observation);
        status != MovementStatus::ready)
        return finish(status);
    const auto& self = observed[check.selfIndex];
    if (duration > settings.horizon)
        return finish(MovementStatus::unsupported, MovementRefusal::duration);
    if (const auto status = validateAvoidanceCommitments(
            {population, check.selfIndex, commitments}, duration, context.work);
        status != MovementStatus::ready)
        return finish(status,
                      status == MovementStatus::unsupported ? MovementRefusal::duration
                                                            : MovementRefusal::none);
    const auto beforeBounds = context.work.used();
    const auto root = trajectory.bounds(0, duration);
    if (measured)
        measured->rootBounds += context.work.used() - beforeBounds;
    if (root.status != MovementStatus::ready)
        return finish(root.status);
    if (!root.bounds)
        return finish(MovementStatus::invalidInput);
    const auto radius = radiusUpper(self);
    if (!radius)
        return finish(MovementStatus::numericRange);
    const auto selfHull = add(point(*radius), point(check.trackingError));
    const auto travel = mul(point(duration), point(settings.maximumActorSpeed));
    const auto bounds =
        selfHull.valid()
            ? motion_detail::peerQueryBounds(
                  root.bounds->minimum(), root.bounds->maximum(), selfHull.hi, travel, settings)
            : std::nullopt;
    if (!bounds)
        return finish(MovementStatus::numericRange);
    const auto beforeQuery = context.work.used();
    const auto found =
        source->query({check.population, check.frame, observation.time, *bounds, observation.body},
                      neighbors,
                      context.work);
    if (measured)
        measured->neighborhood += context.work.used() - beforeQuery;
    if (context.work.exhausted())
        return finish(MovementStatus::workLimit);
    switch (found.status) {
        case NeighborStatus::ready:
            break;
        case NeighborStatus::missingCoverage:
            return finish(MovementStatus::unsupported, MovementRefusal::coverage);
        case NeighborStatus::outputLimit:
            return finish(MovementStatus::phaseLimit);
        case NeighborStatus::numericRange:
            return finish(MovementStatus::numericRange);
        case NeighborStatus::workLimit:
            return finish(MovementStatus::workLimit);
        default:
            return finish(MovementStatus::invalidInput);
    }
    if (found.count > neighbors.size())
        return finish(MovementStatus::invalidInput);
    // Build K external and at most G group sphere records. Include all
    // later group members even if the external reach query omitted them.
    // Each unordered group pair is checked exactly once. O(K+G) scratch,
    // reused across slabs. Query and model-bound costs are separate.
    std::pmr::vector<SweptPeer> peers(&context.memory);
    peers.reserve(found.count);
    for (const auto& member : group) {
        if (!context.work.consume(1))
            return finish(MovementStatus::workLimit);
        if (member.neighborIndex <= check.selfIndex)
            continue;
        const auto peerRadius = radiusUpper(observed[member.neighborIndex]);
        if (!peerRadius)
            return finish(MovementStatus::numericRange);
        const auto hull = add(point(*peerRadius), point(member.trackingError));
        const auto distance = add(add(selfHull, hull), point(settings.clearance));
        if (!distance.valid())
            return finish(MovementStatus::numericRange);
        peers.push_back({{}, distance.hi, nullptr, nullptr, &member.trajectory});
    }
    for (const auto index : neighbors.first(found.count)) {
        if (!context.work.consume(1))
            return finish(MovementStatus::workLimit);
        if (index >= observed.size() || index == check.selfIndex)
            return finish(MovementStatus::invalidInput);
        const auto participant = observationAt(group, index, context.work);
        if (!participant)
            return finish(MovementStatus::workLimit);
        if (*participant)
            continue;
        const auto& other = observed[index];
        const auto peerRadius = radiusUpper(other);
        if (!peerRadius)
            return finish(MovementStatus::numericRange);
        const auto commitment = observationAt(commitments, index, context.work);
        if (!commitment)
            return finish(MovementStatus::workLimit);
        auto distance = add(add(point(selfHull.hi), point(*peerRadius)), point(settings.clearance));
        const auto* entry = *commitment;
        if (entry)
            distance = add(distance, point(entry->trackingError));
        if (!distance.valid())
            return finish(MovementStatus::numericRange);
        peers.push_back({other.observation.state.position,
                         distance.hi,
                         entry ? &entry->engagement : nullptr,
                         entry ? entry->contingency : nullptr,
                         nullptr,
                         entry ? entry->window : nullptr});
    }
    const auto beforeSweep = context.work.used();
    const auto status = verifySweptClearance(trajectory,
                                             *root.bounds,
                                             peers,
                                             settings.maximumActorSpeed,
                                             check.maximumSubdivision,
                                             context);
    if (measured)
        measured->sweeps += context.work.used() - beforeSweep;
    return finish(status,
                  status == MovementStatus::unsupported ? MovementRefusal::coverage
                                                        : MovementRefusal::none);
}
MovementBodyCheck verifyAvoidancePhase(const AvoidancePopulation& population,
                                       const OrcaPhaseCheck& check,
                                       const MovementObservation& observation,
                                       const MovementCandidate& candidate,
                                       MovementTrajectory& trajectory,
                                       std::span<std::size_t> neighbors,
                                       WorkContext& context,
                                       std::span<const AvoidanceCommitment> commitments) {
    return verifyAvoidanceSweep(population,
                                check,
                                observation,
                                &candidate,
                                trajectory,
                                neighbors,
                                context,
                                commitments,
                                std::span<const CoordinatedPhase>{});
}
} // namespace avoidance_detail

namespace {
const MovementObservation& observedAtStart(const CoordinatedPhase& phase) noexcept {
    return phase.observation;
}
const MovementObservation& observedAtStart(const CoordinatedContinuation& phase) noexcept {
    return phase.engagement.observation();
}
const MovementObservation& observedAtStart(const CoordinatedTrace& phase) noexcept {
    return phase.observation;
}
const MovementCandidate* phaseCandidate(const CoordinatedPhase& phase) noexcept {
    return &phase.candidate;
}
const MovementCandidate* phaseCandidate(const CoordinatedContinuation&) noexcept {
    return nullptr;
}
const MovementCandidate* phaseCandidate(const CoordinatedTrace&) noexcept {
    return nullptr;
}
MovementStatus checkDuration(const CoordinatedPhase& phase, double duration) noexcept {
    return phase.candidate.request().duration == duration ? MovementStatus::ready
                                                          : MovementStatus::invalidInput;
}
MovementStatus checkDuration(const CoordinatedContinuation& phase, double duration) noexcept {
    if (phase.trajectory.duration() != duration)
        return MovementStatus::invalidInput;
    return duration < phase.engagement.remaining() ? MovementStatus::ready
                                                   : MovementStatus::unsupported;
}
MovementStatus checkDuration(const CoordinatedTrace& phase, double duration) noexcept {
    return phase.trajectory.duration() == duration ? MovementStatus::ready
                                                   : MovementStatus::invalidInput;
}
MovementStatus checkEndpoints(const CoordinatedPhase&, WorkContext&) {
    return MovementStatus::ready;
}
MovementStatus checkTraceEndpoints(MovementTrajectory& trajectory,
                                   const MovementState& state,
                                   bool endsAtRest,
                                   WorkContext& context) {
    if (!context.work.consume(2))
        return MovementStatus::workLimit;
    const auto start = trajectory.sample(0);
    if (start.status != MovementStatus::ready)
        return start.status;
    if (start.sample.position != state.position || start.sample.velocity != state.velocity
        || start.sample.hostState != state.hostState)
        return MovementStatus::stale;
    const auto end = trajectory.sample(trajectory.duration());
    if (end.status != MovementStatus::ready)
        return end.status;
    return end.sample.position.finite() && end.sample.velocity.finite()
                   && (!endsAtRest || end.sample.velocity == Vec3{})
               ? MovementStatus::ready
               : MovementStatus::invalidInput;
}
MovementStatus checkEndpoints(const CoordinatedContinuation& phase, WorkContext& context) {
    return checkTraceEndpoints(phase.trajectory, observedAtStart(phase).state, true, context);
}
MovementStatus checkEndpoints(const CoordinatedTrace& phase, WorkContext& context) {
    return checkTraceEndpoints(phase.trajectory, phase.observation.state, false, context);
}
template <class Verify>
MovementBodyCheck withSweepScratch(SourceRevision source,
                                   std::size_t capacity,
                                   std::size_t maximumBytes,
                                   WorkContext& context,
                                   Verify verify) noexcept {
    const auto finish = [&](MovementStatus status) {
        return MovementBodyCheck{
            status, MovementRefusal::none, MovementCoverage::wholeMovement, source};
    };
    QuotaResource quota(maximumBytes, context.memory);
    WorkContext proof{context.work, quota};
    try {
        // One index buffer for all sweeps in this call. O(K) capped scratch
        // for K neighbors, plus the shared swept-clearance slab workspace.
        if (!context.work.consume(capacity))
            return finish(MovementStatus::workLimit);
        std::pmr::vector<std::size_t> indices(capacity, &quota);
        const auto checked = verify(std::span(indices), proof);
        return context.work.exhausted() ? finish(MovementStatus::workLimit) : checked;
    } catch (const std::bad_alloc&) {
        return finish(quota.exhausted() ? MovementStatus::memoryLimit
                                        : MovementStatus::allocationFailure);
    } catch (...) {
        return finish(MovementStatus::callbackFailure);
    }
}

template <class Member>
MovementBodyCheck verifyGroup(const AvoidancePopulation& population,
                              std::span<const Member> phases,
                              const CoordinationLimits& limits,
                              WorkContext& context,
                              CoordinationProofWork* measured = nullptr) noexcept {
    const auto source = phases.empty() ? SourceRevision{} : observedAtStart(phases.front()).source;
    const auto finish = [&](MovementStatus status) {
        return MovementBodyCheck{
            status, MovementRefusal::none, MovementCoverage::wholeMovement, source};
    };
    if (phases.size() < 2 || !population.source())
        return finish(MovementStatus::invalidInput);
    if (phases.size() > limits.maximumMembers)
        return finish(MovementStatus::phaseLimit);
    const auto& description = population.source()->description();
    const auto observed = population.source()->observations();
    const auto* first = phaseCandidate(phases.front());
    const auto duration = first ? first->request().duration : phases.front().trajectory.duration();
    std::optional<std::size_t> previous;
    for (const auto& phase : phases) {
        if (!context.work.consume(1))
            return finish(MovementStatus::workLimit);
        const auto& before = observedAtStart(phase);
        if (phase.neighborIndex >= observed.size() || (previous && phase.neighborIndex <= *previous)
            || !nonnegative(phase.trackingError))
            return finish(MovementStatus::invalidInput);
        if (const auto status = checkDuration(phase, duration); status != MovementStatus::ready)
            return finish(status);
        if (before.source != source || before.time != description.sampledAt
            || !sameObservation(observed[phase.neighborIndex].observation, before))
            return finish(MovementStatus::stale);
        previous = phase.neighborIndex;
    }
    const auto capacity = std::min(limits.maximumNeighbors, observed.size() - 1);
    return withSweepScratch(
        source,
        capacity,
        limits.maximumScratchBytes,
        context,
        [&](std::span<std::size_t> indices, WorkContext& proof) {
            for (const auto& phase : phases) {
                if (const auto status = checkEndpoints(phase, proof);
                    status != MovementStatus::ready)
                    return finish(context.work.exhausted() ? MovementStatus::workLimit : status);
                const auto checked = verifyAvoidanceSweep(population,
                                                          {description.revision,
                                                           description.frame,
                                                           phase.neighborIndex,
                                                           phase.trackingError,
                                                           limits.maximumSubdivision},
                                                          observedAtStart(phase),
                                                          phaseCandidate(phase),
                                                          phase.trajectory,
                                                          indices,
                                                          proof,
                                                          {},
                                                          phases,
                                                          measured);
                if (context.work.exhausted())
                    return finish(MovementStatus::workLimit);
                if (checked.status != MovementStatus::ready)
                    return checked;
            }
            return finish(MovementStatus::ready);
        });
}
} // namespace

MovementBodyCheck verifyAvoidanceTrace(const AvoidancePopulation& population,
                                       std::size_t selfIndex,
                                       const MovementObservation& observation,
                                       MovementTrajectory& trajectory,
                                       const AvoidanceTraceLimits& limits,
                                       WorkContext& context) noexcept {
    const auto finish = [&](MovementStatus status,
                            MovementRefusal refusal = MovementRefusal::none) {
        return MovementBodyCheck{
            status, refusal, MovementCoverage::wholeMovement, observation.source};
    };
    if (!context.work.consume(1))
        return finish(MovementStatus::workLimit);
    const auto duration = trajectory.duration();
    if (!valid(observation.source) || !nonnegative(limits.trackingError) || !std::isfinite(duration)
        || duration <= 0)
        return finish(MovementStatus::invalidInput);
    const auto match =
        matchAvoidanceObservation({population, selfIndex}, limits.frame, observation);
    if (match != MovementStatus::ready)
        return finish(match);
    if (duration > population.settings().horizon)
        return finish(MovementStatus::unsupported, MovementRefusal::duration);
    const auto* source = population.source();
    const auto capacity = std::min(limits.maximumNeighbors, source->observations().size() - 1);
    return withSweepScratch(observation.source,
                            capacity,
                            limits.maximumScratchBytes,
                            context,
                            [&](std::span<std::size_t> indices, WorkContext& proof) {
                                const auto endpoint = checkTraceEndpoints(
                                    trajectory, observation.state, false, proof);
                                if (endpoint != MovementStatus::ready)
                                    return finish(endpoint);
                                return verifyAvoidanceSweep(population,
                                                            {source->description().revision,
                                                             limits.frame,
                                                             selfIndex,
                                                             limits.trackingError,
                                                             limits.maximumSubdivision},
                                                            observation,
                                                            nullptr,
                                                            trajectory,
                                                            indices,
                                                            proof,
                                                            {},
                                                            std::span<const CoordinatedTrace>{});
                            });
}

MovementBodyCheck verifyCoordinatedPhases(const AvoidancePopulation& population,
                                          std::span<const CoordinatedPhase> phases,
                                          const CoordinationLimits& limits,
                                          WorkContext& context) noexcept {
    return verifyGroup(population, phases, limits, context);
}

MovementBodyCheck verifyCoordinatedPhases(const AvoidancePopulation& population,
                                          std::span<const CoordinatedPhase> phases,
                                          const CoordinationLimits& limits,
                                          WorkContext& context,
                                          CoordinationProofWork& measured) noexcept {
    measured = {};
    return verifyGroup(population, phases, limits, context, &measured);
}

MovementStatus checkCoordinatedStop(const MovementEngagement& engagement,
                                    const MovementState& terminal,
                                    double sampledAt,
                                    double duration) noexcept {
    // O(1) scalar checks/stack, no allocation, host query, work grant or effect.
    // Exact representability is the group-stop clock contract, not a new
    // restriction on the more general verifyCoordinatedContinuations operation.
    if (!std::isfinite(duration) || duration <= 0 || !std::isfinite(sampledAt))
        return MovementStatus::invalidInput;
    const auto deadline = sampledAt + duration;
    if (!std::isfinite(deadline) || deadline - sampledAt != duration)
        return MovementStatus::numericRange;
    if (duration >= engagement.remaining())
        return MovementStatus::unsupported;
    return terminal.position.finite() && terminal.velocity == Vec3{} ? MovementStatus::ready
                                                                     : MovementStatus::invalidInput;
}

MovementBodyCheck verifyCoordinatedContinuations(const AvoidancePopulation& population,
                                                 std::span<const CoordinatedContinuation> phases,
                                                 const CoordinationLimits& limits,
                                                 WorkContext& context) noexcept {
    return verifyGroup(population, phases, limits, context);
}
MovementBodyCheck verifyCoordinatedTraces(const AvoidancePopulation& population,
                                          std::span<const CoordinatedTrace> phases,
                                          const CoordinationLimits& limits,
                                          WorkContext& context) noexcept {
    return verifyGroup(population, phases, limits, context);
}
} // namespace rgn
