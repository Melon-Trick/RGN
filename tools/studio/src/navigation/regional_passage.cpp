// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "regional_passage.h"
#include "simulation/force_group.h"
#include "detail/candidate_trace.h"
#include "detail/regional_scene.h"
#include "detail/passage_regions.h"
#include "frame_clock.h"
#include "simulation/external_neighbor_feed.h"
#include "simulation/force_permit_coordination.h"
#include <rgn/planning/coordination_schedule.h>
#include <rgn/navigation/regional_route.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <deque>
#include <limits>
#include <ranges>
#include <stdexcept>

namespace rgn::studio {
namespace {
using namespace simulation;
using navigation_detail::CandidateTrace;
using navigation_detail::PassageMap;
using navigation_detail::PassageRegions;
using Status = SearchSourceStatus;
constexpr std::size_t pairMembers = 2, legsPerBody = 2;
constexpr std::uint64_t stopReceiptWork(std::size_t members) noexcept {
    return 2 * members + 1;
}
constexpr std::size_t volumeStyle = 3; // Existing Volume entry in the viewport palette.
constexpr SourceRevision frameRevision{90, 1};
constexpr SearchAction directAction{1}, alternateAction{2};
using Observations = std::pmr::vector<MovementObservation>;

constexpr std::uint64_t
bodyIdentity(std::size_t body, std::uint64_t pairBase, std::uint64_t kind) noexcept {
    constexpr auto groupBase = std::uint64_t{1} << 63;
    constexpr std::uint64_t identitiesPerMember = 6;
    return body < pairMembers ? pairBase + body
                              : groupBase + (body - pairMembers) * identitiesPerMember + kind;
}

constexpr SourceRevision window(std::size_t body, std::size_t leg) noexcept {
    return {bodyIdentity(body, 91, 0), leg + 1};
}
constexpr SourceRevision port(std::size_t body, std::size_t passage = 0) noexcept {
    return {bodyIdentity(body, 93, 1), passage + 1};
}
constexpr SourceRevision proof(std::size_t body, std::size_t passage = 0) noexcept {
    return {bodyIdentity(body, 95, 2), passage + 1};
}
constexpr SourceRevision owner(std::size_t body, std::size_t passage, bool recovery) noexcept {
    return {recovery ? bodyIdentity(body, 99, 4) : bodyIdentity(body, 97, 3), passage + 1};
}
constexpr ExecutionProblem failed(MovementStatus status,
                                  MovementRefusal refusal = MovementRefusal::none) noexcept {
    return {ExecutionIssue::movementFailure, status, refusal};
}
void addProofWork(CoordinationProofWork& total, const CoordinationProofWork& measured) noexcept {
    // O(1) work and retained storage. These disjoint parts are charged
    // by the same cumulative grant, including work in a refused proof.
    total.rootBounds += measured.rootBounds;
    total.neighborhood += measured.neighborhood;
    total.sweeps += measured.sweeps;
}
Status proofFailure(MovementStatus status) noexcept {
    switch (status) {
        case MovementStatus::workLimit:
            return Status::workLimit;
        case MovementStatus::memoryLimit:
            return Status::memoryLimit;
        case MovementStatus::stale:
            return Status::stale;
        case MovementStatus::allocationFailure:
            return Status::allocationFailure;
        case MovementStatus::callbackFailure:
            return Status::callbackFailure;
        default:
            return Status::invalid;
    }
}

ExecutionProblem refinementFailure(const NavigationReport& report) noexcept {
    const auto& issue = report.problem;
    if (issue.movement != MovementStatus::ready)
        return failed(issue.movement, issue.refusal);
    if (issue.issue == NavigationIssue::stale || issue.source == Status::stale
        || report.search.status == SearchStatus::stale)
        return failed(MovementStatus::stale);
    if (issue.issue == NavigationIssue::workLimit || issue.source == Status::workLimit
        || report.search.status == SearchStatus::workLimit)
        return failed(MovementStatus::workLimit);
    if (issue.issue == NavigationIssue::memoryLimit || issue.source == Status::memoryLimit
        || report.search.status == SearchStatus::memoryLimit)
        return failed(MovementStatus::memoryLimit);
    if (issue.source == Status::missingData || report.search.status == SearchStatus::missingData)
        return failed(MovementStatus::missingData);
    if (issue.issue == NavigationIssue::allocationFailure
        || issue.source == Status::allocationFailure)
        return failed(MovementStatus::allocationFailure);
    if (issue.source == Status::callbackFailure)
        return failed(MovementStatus::callbackFailure);
    return failed(MovementStatus::refused);
}

ExecutionProblem populationFailure(NeighborStatus status) noexcept {
    switch (status) {
        case NeighborStatus::stale:
            return failed(MovementStatus::stale, MovementRefusal::coverage);
        case NeighborStatus::missingCoverage:
            return failed(MovementStatus::missingData, MovementRefusal::coverage);
        case NeighborStatus::workLimit:
            return failed(MovementStatus::workLimit);
        case NeighborStatus::memoryLimit:
            return failed(MovementStatus::memoryLimit);
        case NeighborStatus::allocationFailure:
            return failed(MovementStatus::allocationFailure);
        case NeighborStatus::actorLimit:
        case NeighborStatus::outputLimit:
            return failed(MovementStatus::phaseLimit);
        default:
            return failed(MovementStatus::refused);
    }
}

JourneySettings passageProfile(const RegionalPassageSettings& demo,
                               const CoordinatedJourneySettings& options,
                               SceneDomain domain) {
    const auto members = demo.lanes.size();
    // One bit of mixed-radix progress per member with one remaining passage.
    if (members < pairMembers || members >= std::numeric_limits<std::uint64_t>::digits
        || members > options.separation.maximumMembers || members > options.neighbors.maximumActors
        || (members > pairMembers && !options.simultaneous) || !std::isfinite(demo.phaseDuration)
        || demo.phaseDuration <= 0 || !std::isfinite(demo.physicalStep) || demo.physicalStep <= 0
        || std::fmod(demo.phaseDuration, demo.physicalStep) != 0
        || !std::isfinite(demo.maximumBrakeDuration) || demo.maximumBrakeDuration <= 0
        || !demo.maximumWindowBytes || !demo.maximumJointBytes || !demo.passages
        || demo.passages
               > (std::numeric_limits<std::size_t>::max() - 103) / (2 * members * legsPerBody)
        || demo.faultPassage >= demo.passages || !demo.passageStride.finite()
        || !demo.maximumDetailBytes || !demo.maximumRegionalBytes || !demo.maximumIndexBytes)
        throw std::invalid_argument("Invalid regional passage limits");
    auto result =
        domain == SceneDomain::ground ? defaultJourneySettings() : defaultVolumeJourneySettings();
    if (demo.navigationWork)
        result.navigationWork = *demo.navigationWork;
    if (demo.passages > 1)
        for (std::size_t member = 0; member < members; ++member)
            if (demo.lanes[member].goal
                != demo.lanes[demo.laneAt(member, 1)].spawn + demo.passageStride)
                throw std::invalid_argument("Regional passages must share canonical seams");
    if (demo.fallbackWork < stopReceiptWork(members) || demo.fallbackWork >= result.physicalWork)
        throw std::invalid_argument("Invalid regional fallback work grant");
    result.smoothing.enabled = false;
    result.following.enabled = false;
    result.gaze.reset();
    result.physicalStep = demo.physicalStep;
    result.execution.maximumStep = demo.physicalStep;
    if (result.volume)
        result.volume->duration = demo.phaseDuration;
    else
        result.durations.front() = demo.phaseDuration;
    return result;
}

// A declared linear itinerary. Its compact topology is arithmetic and loads
// no detail. Each lookup is O(1) time/space, outside the shared search.
class PassageRoute final : public RegionalRouteTopology {
public:
    PassageRoute(std::size_t member,
                 const RegionalPassageSettings& demo,
                 const PassageMap& map,
                 const std::shared_ptr<const MovementModel>& model) noexcept
        : member_(member), end_(demo.passages * legsPerBody), duration_(demo.phaseDuration),
          map_(map), model_(model) {}
    SourceRevision revision() const noexcept override {
        return {111 + member_, revision_};
    }
    void closePort(std::size_t passage) noexcept {
        closedPassage_ = passage;
        alternative_ = false;
        invalidate();
    }
    SourceRevision replaceDeparture(std::size_t passage, bool alternative) noexcept {
        revisedPassage_ = passage;
        alternative_ = alternative;
        invalidate();
        return PassageMap::anchorOverride(passage, revision_);
    }
    void invalidate() noexcept {
        ++revision_;
    }
    Status exhaustionStatus() const noexcept override {
        return Status::ready;
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        if (state.value > end_)
            return {Status::invalid, false, 0};
        return {Status::ready, state.value == end_, static_cast<double>(end_ - state.value)};
    }
    Status expand(SearchState state, SearchTransitionSink& sink, WorkContext&) override {
        if (state.value > end_)
            return Status::invalid;
        if (state.value < end_) {
            if (const auto edge = action(state))
                (void)sink.offer({{state.value + 1}, *edge, 1, 0});
        }
        return Status::ready;
    }
    RegionalRouteAnchor anchor(SearchState state, WorkContext&) override {
        if (state.value > end_)
            return {Status::invalid, {}};
        const auto passage = state.value / legsPerBody;
        const auto region = revisedPassage_ == passage
                                ? PassageMap::anchorOverride(passage, revision_)
                                : map_.detailRevision(passage);
        return {
            Status::ready,
            RegionalMovementAnchor{region, {state.value == end_ ? 1 : state.value % legsPerBody}}};
    }
    RegionalRouteLink
    link(SearchState from, SearchState target, SearchAction selected, WorkContext&) override {
        if (from.value >= end_ || target.value != from.value + 1 || action(from) != selected)
            return {Status::invalid, {}};
        if (from.value % legsPerBody == 0)
            return {Status::ready, {}};
        return {Status::ready,
                RegionalMovementPort{{1}, {target.value == end_ ? 1u : 0u}, model_, duration_}};
    }

private:
    std::optional<SearchAction> action(SearchState from) const noexcept {
        if (closedPassage_ == from.value / legsPerBody && from.value % legsPerBody) {
            if (!alternative_)
                return {};
            return alternateAction;
        }
        return directAction;
    }
    std::size_t member_, end_;
    double duration_;
    const PassageMap& map_;
    const std::shared_ptr<const MovementModel>& model_;
    std::optional<std::size_t> revisedPassage_, closedPassage_;
    std::uint64_t revision_{1};
    bool alternative_{};
};

struct PassageCoverage final : ForceRegionalCoverage {
    std::size_t body, passage{};
    explicit PassageCoverage(std::size_t body) : body(body) {}
    bool current(SourceRevision revision) const noexcept override {
        const auto first = passage * legsPerBody;
        return revision == window(body, first) || revision == window(body, first + 1);
    }
};

struct Actor {
    SceneWorld world;
    PassageCoverage coverage;
    PassageRegions regions;
    ForceHost host;
    std::optional<MovementExecution> route, hold;
    std::shared_ptr<const navigation_detail::PassageDetail> holdDetail;
    std::unique_ptr<NavigationPlan> successor;
    std::array<std::optional<MovementCandidate>, legsPerBody> candidates;
    PassageRoute topology;
    std::optional<RegionalRouteRepair> repair;
    std::pmr::vector<SearchPathStep> path;
    std::unique_ptr<SearchQuery> search;
    SearchReport itinerary{};
    std::size_t pathBase{};
    bool passageFinished{};

    Actor(const PreviewScene& scene,
          const JourneySettings& profile,
          const RegionalPassageSettings& demo,
          std::size_t member,
          ForcePermitCoordination& coordination,
          PassageMap& map,
          const std::shared_ptr<const MovementModel>& model,
          std::pmr::memory_resource& memory)
        : world(makeSceneWorld(scene, profile, {member + 1}, true)), coverage(member),
          regions(map, member, demo, profile, world, model),
          host(world,
               world,
               {member + 1},
               regions.resting(demo.lanes[member].spawn),
               profile.physics,
               &coordination,
               nullptr,
               nullptr,
               {},
               nullptr,
               ForceRegionalSettings{coverage,
                                     port(member).identity,
                                     demo.maximumBrakeDuration,
                                     profile.execution.positionTolerance,
                                     profile.execution.velocityTolerance,
                                     ForceRegionalSettings::Mode::coordinatedRest}),
          topology(member, demo, map, model), path(&memory) {}
};

enum class Stage {
    start,
    approach,
    localTransition,
    transfer,
    traverse,
    stopping,
    braking,
    stopReceipts
};
}

struct RegionalPassage::Run final : CoordinationScheduleWorld {
    Run(const PreviewScene& scene,
        RegionalPassageSettings demo,
        CoordinatedJourneySettings options,
        RegionalPassageDelivery delivery,
        std::pmr::memory_resource& memory,
        const ExternalNeighborFeed* external)
        : demo(std::move(demo)), options(std::move(options)), delivery(delivery), memory(memory),
          members(this->demo.lanes.size()), external(external),
          profile(passageProfile(this->demo, this->options, scene.definition().domain)),
          config(navigation_detail::regionalConfiguration(profile, scene.revision())),
          collisionBounds(scene.definition().localBounds),
          maximumCollisionBoxes(
              (scene.definition().maximumGeometryBytes - scene.definition().body.retainedBytes())
                  / sizeof(Aabb)
              - scene.definition().platforms.size()),
          model(MovementBuilder(profile.volume ? profile.volume->movement : profile.walk)
                    .build({106, 1})
                    .model),
          regionalMemory(this->demo.maximumRegionalBytes, memory),
          indexMemory(this->demo.maximumIndexBytes, memory),
          regions(scene,
                  this->demo,
                  profile,
                  regionalMemory,
                  delivery == RegionalPassageDelivery::awaitDetail
                      ? std::optional{this->demo.faultPassage + 1}
                      : std::nullopt),
          slots{ForcePermitSlot(proof(0).identity), ForcePermitSlot(proof(1).identity)},
          coordination(
              slots, 1, profile.execution.positionTolerance, profile.execution.velocityTolerance),
          group(this->options.separation), actors(&memory), groupHosts(&memory),
          navigation(profile.navigationWork),
          physics(profile.physicalWork - this->demo.fallbackWork),
          fallback(this->demo.fallbackWork - stopReceiptWork(members)),
          receiptWork(stopReceiptWork(members)), physical{physics, memory}, scratch(&memory),
          observations(members, &memory), neighborInputs(&memory), proposals(members, &memory),
          commands(&memory), engagements(&memory), arrivals(members, &memory),
          guides(members, &memory), jointReceipts(members, &memory), calendarLegs(members, &memory),
          waves(&memory) {
        const auto& settings = this->options;
        if (scene.definition().domain == SceneDomain::mixed || scene.definition().origin != Vec3{}
            || !model || !settings.maximumSlots || (external && !settings.simultaneous)
            || settings.population.horizon < this->demo.phaseDuration
            || !settings.additionalMembers.empty()
            || (members == pairMembers
                && (!settings.subgroups.empty() || settings.maximumAutomaticSubgroups))
            || (settings.simultaneous && delivery != RegionalPassageDelivery::normal
                && delivery != RegionalPassageDelivery::unknownOnce
                && delivery != RegionalPassageDelivery::closeJointPort
                && delivery != RegionalPassageDelivery::awaitDetail)
            || (!settings.simultaneous && delivery == RegionalPassageDelivery::closeJointPort)
            || (delivery == RegionalPassageDelivery::awaitDetail && !this->demo.faultPassage))
            throw std::invalid_argument(
                "Regional passage requires a bounded Ground or Volume scene");
        groupHosts.reserve(members);
        neighborInputs.reserve(members);
        commands.reserve(members);
        engagements.reserve(members);
        waves.reserve(members);
        // Actor contains references to its own world and coverage. Append
        // stable deque elements once, with O(G) storage under the host resource.
        for (std::size_t member = 0; member < members; ++member) {
            auto& actor = actors.emplace_back(
                scene, profile, this->demo, member, coordination, regions, model, memory);
            groupHosts.push_back(&actor.host);
        }
    }

    SourceRevision revision() const noexcept override {
        return actors.front().world.revision();
    }
    Status exhaustionStatus() const noexcept override {
        // The host proposes a bounded subset of possible schedules.
        return members == pairMembers && !external ? Status::ready : Status::unsupported;
    }
    std::span<MovementObservation> observe() {
        for (std::size_t member = 0; member < members; ++member)
            observations[member] = actors[member].host.snapshot();
        return observations;
    }
    std::size_t passageEpoch() const noexcept {
        return crossing + (recoveryStops ? demo.passages : 0);
    }
    SourceRevision routeOwner(std::size_t member) const noexcept {
        return owner(member, passageEpoch(), recoveryStops.has_value());
    }
    bool restarting() const noexcept {
        return recoveryPassage == crossing;
    }
    bool physicalRecovery() const noexcept {
        return restarting() && editPhase == EditPhase::published;
    }
    std::size_t slotPhases() const noexcept {
        return legsPerBody + physicalRecovery();
    }
    bool closedPort(std::size_t member) const noexcept {
        return member == closedMember || (jointClosureMembers & (std::uint64_t{1} << member));
    }
    std::size_t resident() const noexcept {
        std::size_t total = refinement ? refinement->regionalResidentBytes() : 0;
        for (const auto& actor : actors) {
            if (actor.route)
                total += actor.route->regionalResidentBytes();
            if (actor.successor)
                total += actor.successor->regionalResidentBytes();
        }
        return total;
    }
    void fail(ExecutionProblem issue) noexcept {
        if (editPhase == EditPhase::waitingForStop) {
            collisionEdit.reset();
            editPhase = EditPhase::refused;
            editIssue = issue.movement == MovementStatus::workLimit ? EditIssue::workLimit
                                                                    : EditIssue::bodyState;
        }
        problem = issue;
        phase = JourneyPhase::failed;
    }
    void refuse(MovementStatus status = MovementStatus::invalidInput) noexcept {
        fail(failed(status));
    }
    bool running() const noexcept {
        return phase == JourneyPhase::executing || phase == JourneyPhase::stopping;
    }

    AvoidancePopulationBuild population(std::span<const MovementObservation> before,
                                        WorkContext& context,
                                        NeighborSample sample = NeighborSample::observed,
                                        double duration = 0,
                                        std::optional<ExternalNeighborBounds>* proof = nullptr) {
        neighborInputs.clear();
        for (std::size_t i = 0; i < members; ++i) {
            const auto center =
                Aabb::fromCorners(before[i].state.position, before[i].state.position);
            const auto box = center
                                 ? outerBodyBox(*center, actors[i].world.physics.shape.envelope())
                                 : std::nullopt;
            if (!box)
                return {NeighborStatus::numericRange, {}};
            neighborInputs.push_back({before[i], *box, NeighborKnowledge::linearVelocity, {}});
        }
        if (snapshotVersion == std::numeric_limits<std::uint64_t>::max())
            return {NeighborStatus::numericRange, {}};
        const auto time = before.front().time;
        // Without a feed this authored scene owns every body. With a feed,
        // use the completeness region and displacement promise of that feed.
        constexpr auto limit = std::numeric_limits<double>::max();
        auto coverage = Aabb::fromCorners({-limit, -limit, -limit}, {limit, limit, limit});
        if (external) {
            const auto bounds = external->bounds();
            const auto end = body_detail::sumBounds(time, duration).hi;
            if (!bounds || !bounds->revision.identity || !bounds->revision.revision
                || !std::isfinite(bounds->validUntil) || !std::isfinite(end) || duration <= 0
                || bounds->validUntil < end)
                return {NeighborStatus::missingCoverage, {}};
            if (!std::isfinite(bounds->maximumSpeed) || bounds->maximumSpeed < 0
                || bounds->maximumSpeed > options.population.maximumActorSpeed)
                return {NeighborStatus::invalidSettings, {}};
            ExternalNeighborSink sink(neighborInputs, options.neighbors.maximumActors - members);
            const auto capture = external->capture(time, sample, sink, context);
            if (capture.status != NeighborStatus::ready)
                return {capture.status, {}};
            if (external->bounds() != bounds)
                return {NeighborStatus::stale, {}};
            if (capture.frame != frameRevision)
                return {NeighborStatus::incompatibleFrame, {}};
            if (sink.overflowed())
                return {NeighborStatus::actorLimit, {}};
            coverage = capture.coverage;
            if (!coverage)
                return {NeighborStatus::missingCoverage, {}};
            if (proof)
                *proof = ExternalNeighborBounds{bounds->revision, end, bounds->maximumSpeed};
        }
        auto built = NeighborPopulationBuilder()
                         .observations(neighborInputs)
                         .build({{107, ++snapshotVersion}, frameRevision, time, time, coverage},
                                options.neighbors,
                                context.work,
                                context.memory);
        peakPopulationBytes = std::max(peakPopulationBytes, built.statistics.peakRetainedBytes);
        return built.source
                   ? AvoidancePopulation::prepare(built.source, options.population, context.work)
                   : AvoidancePopulationBuild{built.status, {}};
    }
    MovementPreparation holdFor(std::size_t member,
                                const MovementObservation& before,
                                double duration,
                                WorkContext& context) {
        return prepareMovement(*model,
                               {before.state, before.state, before.body, duration},
                               actors[member].world,
                               profile.checks,
                               context.work,
                               context.memory);
    }
    // O(1) lookup and envelope test. The shared lease adds no tile allocation.
    std::shared_ptr<const navigation_detail::PassageDetail>
    holdTile(std::size_t member, const MovementState& state, bool crossed) const noexcept {
        auto tile = regions.borrowResident(regions.detailRevision(crossing + crossed));
        const auto position = Aabb::fromCorners(state.position, state.position);
        const auto box =
            position ? outerBodyBox(*position, actors[member].world.physics.shape.envelope())
                     : std::nullopt;
        if (!tile || !box || tile->bounds.classify(box->minimum()) != PointRelation::inside
            || tile->bounds.classify(box->maximum()) != PointRelation::inside)
            return {};
        return tile;
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext& context) override {
        const auto indices = std::views::iota(std::size_t{0}, members);
        const bool joint =
            std::ranges::all_of(indices, [&](auto index) { return slot.moves(index); });
        if (slot.holds())
            return {Status::ready, false}; // A regional slot requires an advancing member.
        if (!joint && (physicalRecovery() || (external && members == pairMembers)))
            return {Status::ready, false}; // Only group admission covers external actors.
        // The stopped-departure proof binds the displaced body's exact
        // version. Resume it first, before it could receive a new hold.
        if (restarting() && std::ranges::any_of(indices, [&](auto i) {
                return closedPort(i) && !slot.moves(i) && !slot.progress[i];
            }))
            return {Status::ready, false};
        auto before = observe();
        // At most one checked hold per inactive member, reused across both
        // phases. O(G) scratch and hold preparations under the search grant.
        std::pmr::vector<std::optional<MovementCandidate>> holds(&context.memory);
        if (!joint)
            holds.resize(members);
        for (std::size_t i = 0; i < members; ++i) {
            if (slot.moves(i))
                continue;
            if (slot.progress[i] && !actors[i].passageFinished)
                before[i].state = actors[i].candidates.back()->request().terminal;
            if (members > pairMembers) {
                if (!context.work.consume(1))
                    return {Status::workLimit, false};
                if (!holdTile(i, before[i].state, slot.progress[i] || actors[i].passageFinished))
                    return {Status::ready, false};
            }
            auto hold = holdFor(i, before[i], demo.phaseDuration, context);
            if (!hold.candidate)
                return {hold.status == MovementStatus::refused ? Status::ready
                                                               : proofFailure(hold.status),
                        false};
            holds[i] = std::move(hold.candidate);
        }
        // Two legs and at most one connector per member. O(G) temporary records under the search
        // allocator; continuous verification keeps its own bounded scratch.
        std::pmr::vector<const MovementCandidate*> candidates(members, &context.memory);
        std::pmr::vector<CandidateTrace> traces(&context.memory);
        std::pmr::vector<CoordinatedPhase> phases(&context.memory);
        traces.reserve(members);
        phases.reserve(members);
        const auto prefix = std::size_t{physicalRecovery()};
        for (std::size_t phase = 0; phase < slotPhases(); ++phase) {
            phases.clear();
            traces.clear();
            for (std::size_t i = 0; i < members; ++i) {
                const auto& actor = actors[i];
                candidates[i] = !slot.moves(i)   ? &*holds[i]
                                : phase < prefix ? &*recoveryConnectors[i]
                                                 : &*actor.candidates[phase - prefix];
                before[i].state = candidates[i]->request().initial;
                before[i].time = slot.begin + demo.phaseDuration * phase;
            }
            const auto snapshot =
                population(before, context, NeighborSample::forecast, demo.phaseDuration);
            if (!snapshot.population)
                return {snapshot.status == NeighborStatus::workLimit     ? Status::workLimit
                        : snapshot.status == NeighborStatus::memoryLimit ? Status::memoryLimit
                        : snapshot.status == NeighborStatus::stale
                                || snapshot.status == NeighborStatus::missingCoverage
                            ? Status::missingData
                            : Status::invalid,
                        false};
            for (std::size_t i = 0; i < members; ++i) {
                auto& trace = traces.emplace_back(*model, *candidates[i], context);
                phases.push_back({i, before[i], *candidates[i], trace, options.trackingError});
            }
            CoordinationProofWork measured;
            const auto checked = verifyCoordinatedPhases(
                *snapshot.population, phases, options.separation, context, measured);
            addProofWork(calendarProof, measured);
            if (checked.status != MovementStatus::ready)
                return {checked.status == MovementStatus::refused
                                || (checked.status == MovementStatus::unsupported
                                    && checked.refusal == MovementRefusal::coverage)
                            ? Status::ready
                            : proofFailure(checked.status),
                        false};
        }
        return {Status::ready, true};
    }

    void plan();
    bool loadLeg(std::size_t member, std::size_t leg);
    bool planLeg(std::size_t member, std::size_t leg);
    void discardPlans() noexcept;
    bool selectItinerary(std::size_t member);
    void planItineraries();
    void planPassage();
    bool planCalendar();
    bool stageSuccessors();
    ExecutionProblem offerPort(std::size_t member);
    bool validateSlotStart();
    void startSlot();
    ExecutionProblem prepareJointCommands(std::span<const MovementObservation>);
    ExecutionProblem prepareWaveHolds(std::size_t leg);
    bool waveMoves(std::size_t member) const noexcept {
        return members == pairMembers || (waves[currentSlot] & (std::uint64_t{1} << member));
    }
    MovementExecution& waveExecution(std::size_t member) noexcept {
        auto& actor = actors[member];
        return waveMoves(member) ? *actor.route : *actor.hold;
    }
    void stepJoint();
    void rejectJoint(ExecutionProblem);
    void settleJointTransfer();
    void brakeJoint();
    void settleJointStop();
    bool requestCollisionEdit(SourceRevision expected, std::span<const Aabb>);
    EditIssue publishCollisionEdit(std::span<const MovementObservation>);
    std::shared_ptr<const navigation_detail::PassageDetail> borrowNextDetail() const noexcept;
    void finishPassage(std::shared_ptr<const navigation_detail::PassageDetail>);
    void tick();
    void transfer();
    void transferReceipt(const ExecutionReceipt&);
    void settleStop();
    void startFallback(ExecutionProblem);
    void brakePair();
    void reconcileStop();
    void resumeAfterClosure(std::size_t active,
                            const MovementObservation& held,
                            const MovementObservation& moved);
    void prepareRecovery(std::span<const MovementObservation>);
    void waitForDetail(SourceRevision);
    Status publishAvailability(SourceRevision) noexcept;
    Status completeAvailability(SourceRevision) noexcept;
    bool cancelDetailWait() noexcept;
    void step();
    void advance(double elapsed);

    const RegionalPassageSettings demo;
    const CoordinatedJourneySettings options;
    const RegionalPassageDelivery delivery;
    std::pmr::memory_resource& memory;
    const std::size_t members;
    const ExternalNeighborFeed* const external;
    const JourneySettings profile;
    const NavigationConfiguration config;
    const Aabb collisionBounds;
    const std::size_t maximumCollisionBoxes;
    const std::shared_ptr<const MovementModel> model;
    QuotaResource regionalMemory;
    QuotaResource indexMemory;
    std::optional<BoxIndex> obstacleIndex;
    struct CollisionEdit {
        explicit CollisionEdit(std::pmr::memory_resource& memory) : boxes(&memory) {}
        std::pmr::vector<Aabb> boxes;
        std::optional<BoxIndex> index;
    };
    std::optional<CollisionEdit> collisionEdit;
    PassageMap regions;
    // The serial-permit fallback still belongs to the pair policy. Joint
    // transactions detach from this coordinator before opening any port.
    std::array<ForcePermitSlot, pairMembers> slots;
    ForcePermitCoordination coordination;
    ForceGroup group;
    std::pmr::deque<Actor> actors;
    std::pmr::vector<ForceHost*> groupHosts;
    WorkBudget navigation, physics, fallback, receiptWork;
    WorkContext physical;
    std::optional<RegionalRouteRefinement> refinement;
    std::size_t plannedLegs{};
    std::pmr::vector<std::byte> scratch;
    Observations observations;
    std::pmr::vector<NeighborObservation> neighborInputs;
    std::optional<ExternalNeighborBounds> phaseEvidence;
    std::size_t peakPopulationBytes{};
    CoordinationProofWork calendarProof{}, admissionProof{};
    std::pmr::vector<std::optional<MovementCommand>> proposals;
    std::pmr::vector<ForceGroupCommand> commands;
    std::pmr::vector<MovementEngagement> engagements;
    std::optional<AvoidancePopulation> snapshot;
    std::optional<ForceRegionalPeerProof> regionalProof;
    std::optional<MovementPhasePeer> phasePeer;
    std::optional<ForcePermitPeer> forcePeer;
    std::array<std::optional<std::size_t>, pairMembers> order{};
    std::pmr::vector<std::optional<double>> arrivals;
    std::pmr::vector<std::array<PredictionSegment, legsPerBody>> guides;
    std::optional<ExecutionReceiptStatus> lastTransfer, lastStop;
    std::pmr::vector<ExecutionReceipt> jointReceipts;
    std::pmr::vector<std::uint64_t> calendarLegs;
    std::optional<CoordinationSchedule> calendar;
    std::unique_ptr<SearchQuery> calendarQuery;
    std::optional<ExternalNeighborBounds> calendarEvidence;
    std::pmr::vector<std::uint64_t> waves;
    bool pendingJointReceipts{};
    std::optional<std::size_t> closedMember;
    std::optional<std::size_t> recoveryPassage;
    std::optional<Observations> recoveryStops;
    // Only the edited pair may have an extra forecast phase. O(1) records
    // independent of the size of ordinary groups and the route length.
    std::array<std::optional<MovementCandidate>, pairMembers> recoveryConnectors;
    struct DetailWait {
        SourceRevision missing;
        Observations stopped;
        bool published{};
    };
    std::optional<DetailWait> detailWait;
    SearchStatus itineraryStatus{SearchStatus::inProgress};
    EditPhase editPhase{EditPhase::none};
    EditIssue editIssue{EditIssue::none};
    ExecutionProblem problem;
    JourneyPhase phase{JourneyPhase::idle};
    Stage stage{Stage::start};
    std::size_t crossing{}, currentSlot{}, transfers{}, unknownReceipts{}, peakResident{};
    std::size_t simultaneousPassages{};
    bool jointSlot{};
    std::uint64_t jointClosureMembers{};
    bool detailCancelled{};
    std::uint64_t snapshotVersion{};
    std::uint64_t indexWork{};
    double backlog{}, brakeDuration{};
};

void RegionalPassage::Run::plan() {
    phase = JourneyPhase::planning;
    const auto beforeIndex = navigation.used();
    try {
        auto built =
            BoxIndex::build(actors.front().world.physics.sceneObstacles, navigation, indexMemory);
        indexWork = navigation.used() - beforeIndex;
        if (!built) {
            refuse(MovementStatus::workLimit);
            return;
        }
        obstacleIndex.emplace(std::move(*built));
    } catch (const std::bad_alloc&) {
        indexWork = navigation.used() - beforeIndex;
        refuse(indexMemory.exhausted() ? MovementStatus::memoryLimit
                                       : MovementStatus::allocationFailure);
        return;
    }
    if (regions.attachInitialObstacleIndex(*obstacleIndex) != Status::ready) {
        refuse(MovementStatus::stale);
        return;
    }
    for (auto& actor : actors)
        actor.world.physics.obstacleIndex = &*obstacleIndex;
    if (options.transactionBytes < members * sizeof(ForceHost)) {
        refuse(MovementStatus::memoryLimit);
        return;
    }
    scratch.resize(options.transactionBytes);
    if (scratch.capacity() > options.transactionBytes) {
        refuse(MovementStatus::memoryLimit);
        return;
    }
    if (profile.maximumPreviewBytes / sizeof(guides.front()) < members) {
        refuse(MovementStatus::memoryLimit);
        return;
    }
    planItineraries();
}

bool RegionalPassage::Run::selectItinerary(std::size_t member) {
    auto& actor = actors[member];
    if (actor.passageFinished || !actor.path.empty())
        return true;
    // Keep the same bounded search and cumulative grant across frame slices.
    // O(1) control state per actor; the shared search owns its capped records.
    if (!actor.search) {
        if (detailWait && actor.repair) {
            const auto refreshed = actor.repair->refreshTopology(actor.topology.revision());
            if (refreshed != Status::ready) {
                refuse(refreshed == Status::workLimit ? MovementStatus::workLimit
                                                      : MovementStatus::stale);
                return false;
            }
        } else {
            actor.repair.emplace(actor.topology,
                                 actor.world,
                                 actor.host.snapshot().body,
                                 config,
                                 SourceRevision{113 + member, actor.topology.revision().revision},
                                 std::span<RegionalRouteEdge>{},
                                 navigation);
        }
        SearchRegistry registry;
        auto query = registry.create(profile.strategy,
                                     *actor.repair,
                                     {actor.pathBase},
                                     navigation,
                                     profile.searchLimits,
                                     memory);
        if (!query.query) {
            refuse(navigation.exhausted() ? MovementStatus::workLimit : MovementStatus::refused);
            return false;
        }
        actor.search = std::move(query.query);
    }
    actor.itinerary = actor.search->advance(profile.searchExpansionsPerTick);
    const auto& report = actor.itinerary;
    itineraryStatus = report.status;
    if (report.status == SearchStatus::inProgress)
        return false;
    if (report.status != SearchStatus::found
        || report.pathSize != demo.passages * legsPerBody + 1 - actor.pathBase) {
        actor.search.reset();
        refuse(report.status == SearchStatus::workLimit     ? MovementStatus::workLimit
               : report.status == SearchStatus::memoryLimit ? MovementStatus::memoryLimit
               : report.status == SearchStatus::unsupported ? MovementStatus::unsupported
                                                            : MovementStatus::refused);
        return false;
    }
    if (report.pathSize > profile.maximumPathBytes / sizeof(SearchPathStep)) {
        refuse(MovementStatus::memoryLimit);
        return false;
    }
    actor.path.resize(report.pathSize);
    if (actor.path.capacity() > profile.maximumPathBytes / sizeof(SearchPathStep)) {
        refuse(MovementStatus::memoryLimit);
        return false;
    }
    if (actor.search->copyPath(actor.path) != SearchCopyStatus::copied) {
        refuse(MovementStatus::stale);
        return false;
    }
    actor.search.reset();
    return true;
}

void RegionalPassage::Run::planPassage() {
    if (const auto missing = regions.missingDetail(crossing + 1)) {
        waitForDetail(*missing);
        return;
    }
    phase = JourneyPhase::planning;
    currentSlot = 0;
    order = {};
    jointSlot = false;
    for (auto& actor : actors)
        actor.coverage.passage = passageEpoch();
    // One in-flight detail query, O(1) continuation metadata. The same
    // bounded search, leased window and credits survive a frame boundary.
    // Prepare every departure before loading successors. O(G) scheduling
    // per leg, O(1) cursor. An incompatible connector avoids all successor
    // preparations, while departures share the same immutable first tile.
    for (; plannedLegs < members * legsPerBody; ++plannedLegs) {
        const auto member = plannedLegs % members;
        if (!actors[member].passageFinished && !planLeg(member, plannedLegs / members)) {
            if (phase == JourneyPhase::failed)
                discardPlans();
            return;
        }
    }
    if (planCalendar() && stageSuccessors()) {
        if (delivery == RegionalPassageDelivery::invalidateRecovery && restarting())
            actors[*closedMember].topology.invalidate();
        phase = JourneyPhase::executing;
        stage = Stage::start;
    } else if (phase == JourneyPhase::failed)
        discardPlans();
}

void RegionalPassage::Run::planItineraries() {
    for (std::size_t member = 0; member < members; ++member)
        if (!selectItinerary(member)) {
            if (phase == JourneyPhase::failed)
                discardPlans();
            return;
        }
    planPassage();
}

void RegionalPassage::Run::discardPlans() noexcept {
    refinement.reset();
    calendarQuery.reset();
    calendar.reset();
    calendarEvidence.reset();
    recoveryConnectors = {};
    for (auto& actor : actors) {
        actor.route.reset(); // No planned route owns a body at this boundary.
        actor.successor.reset();
        actor.hold.reset();
        actor.holdDetail.reset();
        actor.search.reset();
        actor.candidates = {};
    }
    regions.retireExpired();
}

bool RegionalPassage::Run::loadLeg(std::size_t member, std::size_t leg) {
    auto& actor = actors[member];
    const auto observed = actor.host.snapshot();
    const auto body = observed.body;
    const auto first = crossing * legsPerBody;
    if (!navigation.consume(actor.world.platforms.size())) {
        refuse(MovementStatus::workLimit);
        return false;
    }
    const bool resume = restarting();
    if (resume ? !force_detail::sameObservation(observed, (*recoveryStops)[member])
               : observed.state != actor.regions.resting(regions.point(member, first))) {
        refuse(MovementStatus::stale);
        return false;
    }
    SearchRegistry registry;
    const auto builder =
        NavigationBuilder().body(body, actor.world).configuration(config).search(registry);
    const auto remaining = demo.maximumJointBytes - resident();
    if (!remaining) {
        refuse(MovementStatus::memoryLimit);
        return false;
    }
    const bool needsDeparture = resume && leg == 0 && (closedPort(member) || physicalRecovery());
    if (needsDeparture && !actor.route) {
        refuse(MovementStatus::stale);
        return false;
    }
    const auto* previous = needsDeparture ? &*actor.route : nullptr;
    const auto connector = physicalRecovery()
                               ? std::optional{NavigationStopConnector{model, demo.phaseDuration}}
                               : std::nullopt;
    const auto departure = previous
                               ? std::optional{RegionalStoppedDeparture{*previous,
                                                                        observed,
                                                                        actor.path.front().state,
                                                                        actor.path.back().state,
                                                                        connector}}
                               : std::nullopt;
    refinement.emplace(builder.refineRegional(
        *actor.repair,
        actor.itinerary,
        actor.path,
        first + leg - actor.pathBase,
        actor.regions,
        window(member, passageEpoch() * legsPerBody + leg),
        {profile.checks.maximumBytes, std::min(remaining, demo.maximumWindowBytes)},
        memory,
        departure ? &*departure : nullptr,
        &regionalMemory));
    const auto report = refinement->report();
    if (report.phase == NavigationPhase::failed) {
        fail(regionalMemory.exhausted() && !regionalMemory.allocationFailed()
                 ? failed(MovementStatus::memoryLimit)
                 : refinementFailure(report));
        return false;
    }
    peakResident = std::max(peakResident, resident());
    return true;
}

bool RegionalPassage::Run::planLeg(std::size_t member, std::size_t leg) {
    if (!refinement && !loadLeg(member, leg))
        return false;
    const auto report = refinement->advance(profile.searchExpansionsPerTick);
    peakResident = std::max(peakResident, resident());
    if (report.phase == NavigationPhase::planning)
        return false;
    auto plan = refinement->takePlan();
    refinement.reset();
    if (!plan) {
        fail(refinementFailure(report));
        return false;
    }
    const auto phases = plan->prepared()->phases();
    const bool prefix = leg == 0 && physicalRecovery();
    if (phases.size() != 1 + std::size_t{prefix}
        || std::ranges::any_of(phases, [this](const auto& phase) {
               return phase.candidate.request().duration != demo.phaseDuration;
           })) {
        refuse(MovementStatus::unsupported);
        return false;
    }
    auto& actor = actors[member];
    if (prefix)
        recoveryConnectors[member] = phases.front().candidate;
    actor.candidates[leg] = phases.back().candidate;
    const auto& prepared = actor.candidates[leg]->request();
    guides[member][leg] = {prepared.initial.position, prepared.terminal.position, volumeStyle};
    if (leg == 0) {
        if (restarting()) {
            actor.route.reset();
            actor.hold.reset();
        }
        if (!plan->execution(actor.route, routeOwner(member))) {
            refuse(MovementStatus::refused);
            return false;
        }
    } else {
        actor.successor = std::move(plan);
    }
    return true;
}

bool RegionalPassage::Run::stageSuccessors() {
    for (std::size_t member = 0; member < actors.size(); ++member) {
        auto& actor = actors[member];
        if (!actor.successor)
            continue;
        const auto permit = port(member, passageEpoch());
        const auto status =
            jointSlot ? actor.successor->stageRegional(*actor.route, permit, demo.maximumJointBytes)
                      : actor.successor->stageCoordinatedRegional(
                            *actor.route, permit, demo.maximumJointBytes);
        if (status != MovementStatus::ready) {
            refuse(status);
            return false;
        }
        actor.successor.reset();
    }
    return true;
}

bool RegionalPassage::Run::planCalendar() {
    if (!calendarQuery) {
        if (external)
            calendarEvidence = external->bounds();
        for (std::size_t member = 0; member < members; ++member)
            calendarLegs[member] = !actors[member].passageFinished;
        auto built = CoordinationSchedule::build(*this,
                                                 calendarLegs,
                                                 {actors.front().host.snapshot().time,
                                                  slotPhases() * demo.phaseDuration,
                                                  profile.execution.timeTolerance,
                                                  members,
                                                  options.maximumSlots,
                                                  options.simultaneous,
                                                  false,
                                                  options.subgroups,
                                                  options.maximumAutomaticSubgroups},
                                                 {108, passageEpoch() + 1},
                                                 navigation);
        if (!built.schedule) {
            refuse(navigation.exhausted() ? MovementStatus::workLimit
                                          : MovementStatus::invalidSettings);
            return false;
        }
        calendar.emplace(std::move(*built.schedule));
        SearchRegistry registry;
        auto query = registry.create(
            profile.strategy, *calendar, {0}, navigation, profile.searchLimits, memory);
        if (!query.query) {
            refuse(navigation.exhausted() ? MovementStatus::workLimit : MovementStatus::refused);
            return false;
        }
        calendarQuery = std::move(query.query);
    }
    if (external && external->bounds() != calendarEvidence) {
        fail(failed(MovementStatus::stale, MovementRefusal::coverage));
        return false;
    }
    const auto report = calendarQuery->advance(profile.searchExpansionsPerTick);
    if (external && external->bounds() != calendarEvidence) {
        fail(failed(MovementStatus::stale, MovementRefusal::coverage));
        return false;
    }
    if (report.status == SearchStatus::inProgress)
        return false;
    std::pmr::vector<SearchPathStep> storage(members + 1, &memory);
    if (report.status != SearchStatus::found || report.pathSize < 2
        || report.pathSize > storage.size()) {
        refuse(report.status == SearchStatus::workLimit     ? MovementStatus::workLimit
               : report.status == SearchStatus::memoryLimit ? MovementStatus::memoryLimit
               : report.status == SearchStatus::unsupported ? MovementStatus::unsupported
               : report.status == SearchStatus::missingData ? MovementStatus::missingData
                                                            : MovementStatus::refused);
        return false;
    }
    auto path = std::span(storage).first(report.pathSize);
    if (calendarQuery->copyPath(path) != SearchCopyStatus::copied) {
        refuse(navigation.exhausted() ? MovementStatus::workLimit : MovementStatus::stale);
        return false;
    }
    std::pmr::vector<std::uint64_t> progress(members, &memory);
    waves.clear();
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        const auto slot = calendar->readSlot(report, path, i, progress, navigation);
        if (!slot.slot || slot.slot->holds()) {
            refuse(navigation.exhausted() ? MovementStatus::workLimit
                                          : MovementStatus::invalidInput);
            return false;
        }
        if (members > pairMembers) {
            std::uint64_t moving{};
            for (std::size_t member = 0; member < members; ++member)
                if (slot.slot->moves(member))
                    moving |= std::uint64_t{1} << member;
            waves.push_back(moving);
            jointSlot = true;
        } else if (!slot.slot->movingMember())
            jointSlot = true;
        else if (i < order.size())
            order[i] = slot.slot->movingMember();
    }
    calendarQuery.reset();
    calendar.reset();
    calendarEvidence.reset();
    if (!jointSlot && delivery == RegionalPassageDelivery::closeJointPort
        && crossing == demo.faultPassage) {
        refuse(MovementStatus::unsupported);
        return false;
    }
    return true;
}

bool RegionalPassage::Run::validateSlotStart() {
    const auto before = observe();
    if (!std::ranges::all_of(before,
                             [&](const auto& body) {
                                 return !body.owner && body.time == before.front().time
                                        && body.state.velocity == Vec3{};
                             })
        || !std::ranges::all_of(slots, [](const auto& slot) {
               return slot.state() == CoordinationPermitState::idle;
           })) {
        refuse(MovementStatus::stale);
        return false;
    }
    if (detailWait) {
        for (std::size_t member = 0; member < members; ++member)
            if (!force_detail::sameObservation(before[member], detailWait->stopped[member])) {
                discardPlans();
                refuse(MovementStatus::stale);
                return false;
            }
        detailWait.reset();
    }
    // One version check per member before either owner receives a command.
    // The prepared plan no longer borrows the topology after transfer.
    if (!std::ranges::all_of(actors, [](const Actor& actor) {
            return actor.passageFinished
                   || (actor.repair && actor.repair->revision() == actor.itinerary.revision);
        })) {
        discardPlans();
        refuse(MovementStatus::stale);
        return false;
    }
    if (restarting() && currentSlot == 0
        && !std::ranges::equal(before, *recoveryStops, force_detail::sameObservation)) {
        discardPlans();
        refuse(MovementStatus::stale);
        return false;
    }
    return true;
}

ExecutionProblem RegionalPassage::Run::offerPort(std::size_t member) {
    auto& actor = actors[member];
    const auto epoch = passageEpoch();
    return actor.host.offerRegionalContinuation({port(member, epoch),
                                                 routeOwner(member),
                                                 window(member, epoch * legsPerBody),
                                                 window(member, epoch * legsPerBody + 1),
                                                 actor.candidates.front()->request().terminal},
                                                physical);
}

void RegionalPassage::Run::startSlot() {
    if (!validateSlotStart())
        return;
    const auto active = *order[currentSlot], peer = 1 - active;
    auto& mover = actors[active];
    auto& waiting = actors[peer];
    const auto before = observe();
    WorkContext preparation{navigation, memory};
    const auto held = holdFor(peer, before[peer], legsPerBody * demo.phaseDuration, preparation);
    if (!held.candidate) {
        fail(failed(held.status, held.refusal));
        return;
    }
    // The hold and the later route are separate physical grants. Offer the
    // port only when this body is about to use its regional grant.
    const auto offered = offerPort(active);
    if (offered.issue != ExecutionIssue::none) {
        fail(offered);
        return;
    }
    waiting.hold.emplace(model,
                         *held.candidate,
                         waiting.world,
                         profile.execution,
                         SourceRevision{109 + peer, passageEpoch() * members + currentSlot + 1},
                         navigation,
                         memory);
    const auto begin = [&](Actor& actor, MovementExecution& execution) {
        const auto proposal = execution.propose(actor.host.snapshot(), demo.physicalStep);
        if (!proposal.command) {
            fail(proposal.update.report.problem);
            return false;
        }
        const auto receipt = actor.host.submit(*proposal.command, physical);
        const auto result = execution.acknowledge(receipt);
        if (result.event != ExecutionEvent::began) {
            fail(result.report.problem);
            return false;
        }
        return true;
    };
    if (begin(waiting, *waiting.hold) && begin(mover, *mover.route))
        stage = Stage::approach;
}

void RegionalPassage::Run::settleJointTransfer() {
    for (std::size_t member = 0; member < members; ++member) {
        const auto result = waveExecution(member).acknowledge(jointReceipts[member]);
        if (result.event != ExecutionEvent::began) {
            fail(result.report.problem);
            return;
        }
    }
    pendingJointReceipts = false;
    lastTransfer = ExecutionReceiptStatus::applied;
    transfers += members == pairMembers
                     ? members
                     : static_cast<std::size_t>(std::popcount(waves[currentSlot]));
    stage = Stage::traverse;
}

void RegionalPassage::Run::rejectJoint(ExecutionProblem issue) {
    if (stage == Stage::start && group.regionalSlotBound()) {
        const auto current = observe();
        if (std::ranges::none_of(current,
                                 [](const auto& body) { return body.owner.has_value(); })) {
            for (std::size_t member = 0; member < members; ++member)
                actors[member].host.revokeRegionalContinuation(port(member, passageEpoch()));
            if (group.releaseRegionalSlot())
                discardPlans();
        }
    }
    fail(issue);
}

ExecutionProblem RegionalPassage::Run::prepareWaveHolds(std::size_t leg) {
    WorkContext context{navigation, memory};
    for (std::size_t member = 0; member < members; ++member) {
        if (waveMoves(member))
            continue;
        auto& actor = actors[member];
        const auto before = actor.host.snapshot();
        if (!navigation.consume(1))
            return failed(MovementStatus::workLimit);
        if (before.owner || before.state.velocity != Vec3{})
            return {ExecutionIssue::staleObservation};
        if (leg == 0) {
            // A hold owns a shared lease only on its current tile. O(1)
            // lookup and retained reference per inactive member, under the
            // same tile quota. The complete host sweep is charged separately.
            actor.holdDetail = holdTile(member, before.state, actor.passageFinished);
            if (!actor.holdDetail)
                return failed(MovementStatus::missingData, MovementRefusal::coverage);
        }
        const auto hold = holdFor(member, before, demo.phaseDuration, context);
        if (!hold.candidate)
            return failed(hold.status, hold.refusal);
        actor.hold.emplace(
            model,
            *hold.candidate,
            actor.world,
            profile.execution,
            SourceRevision{bodyIdentity(member, 109, 5),
                           (passageEpoch() * members + currentSlot) * legsPerBody + leg + 1},
            navigation,
            memory);
    }
    return {};
}

ExecutionProblem
RegionalPassage::Run::prepareJointCommands(std::span<const MovementObservation> before) {
    commands.clear();
    for (std::size_t member = 0; member < members; ++member) {
        auto proposal = waveExecution(member).propose(before[member], demo.physicalStep);
        if (!proposal.command)
            return proposal.update.report.problem;
        proposals[member] = std::move(proposal.command);
        commands.push_back({*proposals[member], member, options.trackingError});
    }
    return {};
}

void RegionalPassage::Run::stepJoint() {
    if (pendingJointReceipts) {
        if (stage == Stage::stopReceipts)
            settleJointStop();
        else
            settleJointTransfer();
        return;
    }
    if (stage == Stage::braking) {
        brakeJoint();
        return;
    }
    const auto indices = std::views::iota(std::size_t{0}, members);
    if (!jointClosureMembers && delivery == RegionalPassageDelivery::closeJointPort
        && crossing == demo.faultPassage && stage == Stage::traverse
        && std::ranges::any_of(indices, [&](auto i) {
               return waveMoves(i) && actors[i].host.snapshot().state.velocity != Vec3{};
           })) {
        for (const auto i : indices)
            if (waveMoves(i)) {
                jointClosureMembers |= std::uint64_t{1} << i;
                actors[i].topology.closePort(crossing);
            }
        brakeDuration = demo.maximumBrakeDuration;
        phase = JourneyPhase::stopping;
        stage = Stage::braking;
        return;
    }
    if (stage == Stage::start) {
        if (!validateSlotStart())
            return;
        if (const auto bound = group.bindRegionalSlot(groupHosts, coordination, physics);
            bound != MovementStatus::ready) {
            discardPlans();
            refuse(bound);
            return;
        }
        for (std::size_t member = 0; member < members; ++member) {
            if (!waveMoves(member))
                continue;
            if (const auto issue = offerPort(member); issue.issue != ExecutionIssue::none) {
                rejectJoint(issue);
                return;
            }
        }
    }
    if (stage == Stage::start || stage == Stage::transfer) {
        const auto issue = prepareWaveHolds(stage == Stage::start ? 0 : 1);
        if (issue.issue != ExecutionIssue::none) {
            rejectJoint(issue);
            return;
        }
    }

    // Reserve the receipt reads before committing any effects. Commands and
    // delayed receipts reuse O(G) storage for the configured G members.
    if (!physics.consume(members)) {
        rejectJoint(failed(MovementStatus::workLimit));
        return;
    }
    const auto before = observe();
    if (const auto issue = prepareJointCommands(before); issue.issue != ExecutionIssue::none) {
        rejectJoint(issue);
        return;
    }
    std::optional<AvoidancePopulation> admission;
    std::optional<ExternalNeighborBounds> admittedEvidence;
    if (stage == Stage::start || stage == Stage::localTransition || stage == Stage::transfer) {
        auto built = population(
            before, physical, NeighborSample::observed, demo.phaseDuration, &admittedEvidence);
        if (!built.population) {
            rejectJoint(populationFailure(built.status));
            return;
        }
        admission = std::move(built.population);
    } else if (external) {
        // Reuse only the admitted trace under its original displacement
        // promise. O(1) time/state per tick; no new index or proof allocation.
        const auto bounds = external->bounds();
        const auto& command = commands.front().command;
        const auto end =
            body_detail::sumBounds(before.front().time, command.end() - command.begin());
        if (!phaseEvidence || !bounds || bounds->revision != phaseEvidence->revision
            || !(bounds->validUntil >= phaseEvidence->validUntil)
            || !(bounds->maximumSpeed == phaseEvidence->maximumSpeed) || !end.valid()
            || end.hi > phaseEvidence->validUntil) {
            rejectJoint(failed(MovementStatus::stale, MovementRefusal::coverage));
            return;
        }
    }
    CoordinationProofWork measured;
    const auto applied =
        group.apply(commands, scratch, physics, admission ? &*admission : nullptr, {}, &measured);
    addProofWork(admissionProof, measured);
    if (applied.issue != ExecutionIssue::none) {
        rejectJoint(applied);
        return;
    }
    if (admission)
        phaseEvidence = admittedEvidence;

    WorkBudget reserved(members);
    WorkContext settlement{reserved, memory};
    for (std::size_t member = 0; member < members; ++member) {
        const auto& command = commands[member].command;
        jointReceipts[member] =
            actors[member].host.reconcile(command.execution(), command.sequence(), settlement);
    }
    if (stage == Stage::transfer) {
        pendingJointReceipts = true;
        if (delivery == RegionalPassageDelivery::unknownOnce && crossing == demo.faultPassage
            && !unknownReceipts) {
            const auto delayed = members > pairMembers ? std::bit_width(waves[currentSlot]) - 1 : 0;
            const auto& command = commands[delayed].command;
            const auto pending = actors[delayed].route->acknowledge(
                {command.execution(), command.sequence(), ExecutionReceiptStatus::unknown});
            if (pending.event != ExecutionEvent::awaitingReceipt) {
                fail(pending.report.problem);
                return;
            }
            lastTransfer = ExecutionReceiptStatus::unknown;
            ++unknownReceipts;
            return;
        }
        settleJointTransfer();
        return;
    }
    const auto active = members > pairMembers ? std::countr_zero(waves[currentSlot]) : 0;
    const auto& reference = commands[active].command;
    const auto expected = stage == Stage::start || stage == Stage::localTransition
                              ? ExecutionEvent::began
                          : reference.final() ? ExecutionEvent::completed
                                              : ExecutionEvent::advanced;
    auto nextDetail = expected == ExecutionEvent::completed ? borrowNextDetail() : nullptr;
    for (std::size_t member = 0; member < members; ++member) {
        const auto result = waveExecution(member).acknowledge(jointReceipts[member]);
        const auto event =
            !waveMoves(member) && reference.phaseFinal() ? ExecutionEvent::completed : expected;
        if (result.event != event) {
            fail(result.report.problem);
            return;
        }
    }
    if (expected == ExecutionEvent::began) {
        if (stage == Stage::localTransition)
            recoveryConnectors = {};
        stage = Stage::approach;
    } else if (expected == ExecutionEvent::completed) {
        if (!group.releaseRegionalSlot()) {
            refuse(MovementStatus::stale);
            return;
        }
        for (std::size_t member = 0; member < members; ++member) {
            auto& actor = actors[member];
            if (!waveMoves(member)) {
                actor.hold.reset();
                actor.holdDetail.reset();
                continue;
            }
            if (crossing + 1 == demo.passages)
                arrivals[member] = actor.route->arrival()->time;
            actor.passageFinished = true;
            actor.route.reset();
            actor.candidates = {};
        }
        regions.retireExpired();
        if (members > pairMembers && ++currentSlot < waves.size()) {
            stage = Stage::start;
            return;
        }
        if (members == pairMembers || waves.size() == 1)
            ++simultaneousPassages;
        finishPassage(std::move(nextDetail));
    } else if (reference.regionalContinuation()) {
        stage = Stage::transfer;
    } else if (physicalRecovery() && reference.phaseFinal()) {
        stage = Stage::localTransition;
    }
}

void RegionalPassage::Run::brakeJoint() {
    engagements.clear();
    struct ReleaseEngagements {
        std::pmr::vector<MovementEngagement>& engagements;
        ~ReleaseEngagements() {
            engagements.clear();
        }
    };
    const ReleaseEngagements release{engagements};
    for (std::size_t member = 0; member < members; ++member) {
        auto engagement = waveExecution(member).engagement();
        if (!engagement) {
            refuse(MovementStatus::stale);
            return;
        }
        engagements.push_back(std::move(*engagement));
    }
    WorkContext context{fallback, memory};
    const auto before = observe();
    auto current = population(before, context, NeighborSample::observed, brakeDuration);
    if (!current.population) {
        fail(populationFailure(current.status));
        return;
    }
    for (std::size_t member = 0; member < members; ++member)
        waveExecution(member).requestInterruption();
    if (const auto issue = prepareJointCommands(before); issue.issue != ExecutionIssue::none) {
        fail(issue);
        return;
    }
    const auto stopped = group.stopEarly(
        commands, engagements, *current.population, brakeDuration, scratch, fallback);
    if (stopped.issue != ExecutionIssue::none) {
        lastStop = ExecutionReceiptStatus::declined;
        fail(stopped);
        return;
    }
    WorkContext settlement{receiptWork, memory};
    pendingJointReceipts = true;
    for (std::size_t member = 0; member < members; ++member) {
        const auto& command = commands[member].command;
        jointReceipts[member] =
            actors[member].host.reconcile(command.execution(), command.sequence(), settlement);
    }
    const auto indices = std::views::iota(std::size_t{0}, members);
    const auto holder = std::ranges::find_if(indices, [&](auto i) { return !waveMoves(i); });
    const auto delayed = holder == indices.end() ? 0 : *holder;
    const auto& command = commands[delayed].command;
    const auto pending = waveExecution(delayed).acknowledge(
        {command.execution(), command.sequence(), ExecutionReceiptStatus::unknown});
    if (pending.event != ExecutionEvent::awaitingReceipt) {
        fail(pending.report.problem);
        return;
    }
    lastStop = ExecutionReceiptStatus::unknown;
    ++unknownReceipts;
    stage = Stage::stopReceipts;
}

bool RegionalPassage::Run::requestCollisionEdit(SourceRevision expected,
                                                std::span<const Aabb> boxes) {
    if (phase != JourneyPhase::executing || !jointSlot || stage != Stage::traverse
        || members != pairMembers || external || delivery != RegionalPassageDelivery::normal
        || expected != revision() || collisionEdit
        || std::ranges::none_of(actors, [](const auto& actor) {
               return actor.host.snapshot().state.velocity != Vec3{};
           }))
        return false;
    const auto reject = [this](EditIssue issue) {
        collisionEdit.reset();
        editPhase = EditPhase::refused;
        editIssue = issue;
        return false;
    };
    if (expected.revision == std::numeric_limits<std::uint64_t>::max())
        return reject(EditIssue::revisionExhausted);
    if (boxes.size() > maximumCollisionBoxes)
        return reject(EditIssue::geometryLimit);
    // The existing group brake requires its full interval to fit strictly
    // inside both current phases. Reject a late edit without changing them.
    if (!std::ranges::all_of(actors, [this](const auto& actor) {
            const auto active = actor.route ? actor.route->engagement() : std::nullopt;
            return active && demo.maximumBrakeDuration < active->remaining();
        }))
        return reject(EditIssue::bodyState);
    // Copy B input boxes in O(B) work/storage. Both indices and the new
    // geometry coexist under the existing index quota until publication.
    // The index build charges its own work to the same navigation grant.
    WorkBudget staging(navigation.limit() - navigation.used());
    const auto chargeStaging = [&] {
        // Staging is synchronous and the parent has no other borrower here.
        // Charge only performed work so a rejected edit does not latch the
        // parent's exhaustion flag while the original route still owns it.
        (void)navigation.consume(staging.used());
        indexWork += staging.used();
    };
    try {
        if (navigation.exhausted() || !staging.consume(boxes.size()))
            return reject(EditIssue::workLimit);
        if (std::ranges::any_of(boxes, [this](const auto& box) {
                return collisionBounds.classify(box.minimum()) == PointRelation::outside
                       || collisionBounds.classify(box.maximum()) == PointRelation::outside;
            })) {
            chargeStaging();
            return reject(EditIssue::buildOrDefinition);
        }
        auto& edit = collisionEdit.emplace(indexMemory);
        edit.boxes.assign(boxes.begin(), boxes.end());
        auto index = BoxIndex::build(edit.boxes, staging, indexMemory);
        chargeStaging();
        if (!index)
            return reject(EditIssue::workLimit);
        edit.index.emplace(std::move(*index));
    } catch (const std::bad_alloc&) {
        chargeStaging();
        return reject(indexMemory.exhausted() && !indexMemory.allocationFailed()
                          ? EditIssue::geometryLimit
                          : EditIssue::allocation);
    }
    editPhase = EditPhase::waitingForStop;
    editIssue = EditIssue::none;
    brakeDuration = demo.maximumBrakeDuration;
    stage = Stage::braking;
    phase = JourneyPhase::stopping;
    return true;
}

EditIssue RegionalPassage::Run::publishCollisionEdit(std::span<const MovementObservation> stopped) {
    const auto current = revision();
    const SourceRevision next{current.identity, current.revision + 1};
    const auto& index = *collisionEdit->index;
    // For G stationary bodies and P parts each, O(G) checks with O(1)
    // temporary control per body. The existing domain and collision proofs
    // charge their own queries. Supports, shapes and poses are unchanged,
    // so separation already proved by the common stop still applies.
    for (std::size_t member = 0; member < members; ++member) {
        auto& actor = actors[member];
        const auto& observation = stopped[member];
        const auto& world = actor.world.physics;
        if (observation.source != current || observation.time != stopped.front().time
            || !actor.host.canPublishScene() || observation.state.hostState != 0 || world.yaw)
            return EditIssue::bodyState;
        BoxBodyWorld candidate(world.body,
                               next,
                               world.field,
                               world.shape,
                               world.kicks,
                               world.plane,
                               world.maximumSubdivision);
        candidate.sceneObstacles = index.boxes();
        candidate.obstacleIndex = &index;
        const ForceMotion still{observation.state.position, {}, {}, {}};
        ForceTrajectory pose(still, 0, 0);
        const auto domain = actor.world.checkDomain(pose, physical);
        const auto checked = domain.status == MovementStatus::ready
                                 ? candidate.validateActual(observation.body, pose, physical)
                                 : domain;
        if (checked.status == MovementStatus::workLimit)
            return EditIssue::workLimit;
        if (checked.status == MovementStatus::refused
            && checked.refusal == MovementRefusal::collision)
            return EditIssue::collision;
        if (checked.status != MovementStatus::ready || checked.source != next
            || checked.coverage != MovementCoverage::wholeMovement)
            return EditIssue::bodyState;
    }
    const auto published = regions.publishCollision(next, index);
    if (published != Status::ready)
        return published == Status::numericRange ? EditIssue::revisionExhausted
                                                 : EditIssue::bodyState;
    // Commit on the owner thread. Once the map accepts, update all borrowers
    // without callbacks or allocations, then destroy the old index. O(G)
    // control work, excluding retirement of the old index's storage.
    for (std::size_t member = 0; member < members; ++member) {
        auto& actor = actors[member];
        actor.world.physics.version = next;
        actor.world.physics.sceneObstacles = index.boxes();
        actor.world.physics.obstacleIndex = &index;
        actor.host.publishedScene(stopped[member].state.support, profile.physics);
    }
    obstacleIndex.reset();
    return EditIssue::none;
}

void RegionalPassage::Run::settleJointStop() {
    const auto observed = observe();
    for (std::size_t member = 0; member < members; ++member) {
        const auto& receipt = jointReceipts[member];
        if (receipt.status != ExecutionReceiptStatus::applied || !receipt.observation
            || !force_detail::sameObservation(*receipt.observation, observed[member])
            || receipt.observation->owner || receipt.observation->state.velocity != Vec3{}) {
            fail({ExecutionIssue::invalidReceipt});
            return;
        }
    }
    for (std::size_t member = 0; member < members; ++member) {
        const auto result = waveExecution(member).acknowledge(jointReceipts[member]);
        if (result.event != ExecutionEvent::interrupted) {
            fail(result.report.problem);
            return;
        }
    }
    if (!group.releaseRegionalSlot()) {
        refuse(MovementStatus::stale);
        return;
    }
    pendingJointReceipts = false;
    lastStop = ExecutionReceiptStatus::applied;
    if (collisionEdit) {
        regions.retireExpired();
        editIssue = publishCollisionEdit(observed);
        editPhase = editIssue == EditIssue::none ? EditPhase::published : EditPhase::refused;
        if (editPhase == EditPhase::refused) {
            collisionEdit.reset();
            phase = JourneyPhase::stopped;
        } else {
            prepareRecovery(observe());
        }
        jointSlot = false;
        order = {};
        return;
    }
    prepareRecovery(observed);
}

void RegionalPassage::Run::tick() {
    const auto active = *order[currentSlot];
    auto& mover = actors[active];
    auto& waiting = actors[1 - active];
    if (!closedMember
        && (delivery == RegionalPassageDelivery::closePort
            || delivery == RegionalPassageDelivery::invalidateRecovery)
        && crossing == demo.faultPassage && stage == Stage::traverse
        && mover.host.snapshot().state.velocity != Vec3{}) {
        closedMember = active;
        mover.topology.closePort(crossing);
        startFallback(failed(MovementStatus::stale));
        return;
    }
    // Reserve one settlement per member before either owner issues a command.
    if (!physics.consume(members)) {
        startFallback(failed(MovementStatus::workLimit));
        return;
    }
    WorkBudget reserved(members);
    auto travel = mover.route->propose(mover.host.snapshot(), demo.physicalStep);
    auto hold = waiting.hold->propose(waiting.host.snapshot(), demo.physicalStep);
    if (!travel.command || !hold.command
        || travel.command->end() - travel.command->begin()
               != hold.command->end() - hold.command->begin()) {
        refuse(MovementStatus::stale);
        return;
    }
    if (delivery == RegionalPassageDelivery::exhaustDuringPassage && crossing == demo.faultPassage
        && stage == Stage::traverse && travel.command->before().state.velocity != Vec3{})
        static_cast<void>(physics.consume(physics.limit() - physics.used()));
    const auto committed = ForceGroup::advanceRegionalPair(
        waiting.host, *hold.command, mover.host, *travel.command, scratch, physics);
    if (committed.issue != ExecutionIssue::none) {
        const auto refused = ForceGroup::declineRegionalPair(
            waiting.host, *hold.command, mover.host, *travel.command, committed, reserved);
        if (!refused) {
            fail(committed);
            return;
        }
        const auto waited = waiting.hold->acknowledge((*refused)[0]);
        const auto moved = mover.route->acknowledge((*refused)[1]);
        if (waited.event == ExecutionEvent::declined && moved.event == ExecutionEvent::declined)
            startFallback(committed);
        else
            fail({ExecutionIssue::invalidReceipt});
        return;
    }
    WorkContext receipts{reserved, memory};
    auto nextDetail =
        travel.command->final() && (currentSlot + 1 == order.size() || !order[currentSlot + 1])
            ? borrowNextDetail()
            : nullptr;
    const auto waited = waiting.hold->acknowledge(
        waiting.host.reconcile(hold.command->execution(), hold.command->sequence(), receipts));
    const auto moved = mover.route->acknowledge(
        mover.host.reconcile(travel.command->execution(), travel.command->sequence(), receipts));
    if (waited.event != ExecutionEvent::advanced && waited.event != ExecutionEvent::completed) {
        fail(waited.report.problem);
        return;
    }
    if (moved.event != ExecutionEvent::advanced && moved.event != ExecutionEvent::completed) {
        fail(moved.report.problem);
        return;
    }
    if (stage == Stage::approach && travel.command->regionalContinuation()) {
        stage = Stage::transfer;
        return;
    }
    if (const auto arrived = mover.route->arrival()) {
        if (!waiting.hold->arrival() || waiting.host.snapshot().owner || arrived->owner
            || slots[active].state() != CoordinationPermitState::idle
            || arrived->time != waiting.host.snapshot().time) {
            refuse(MovementStatus::stale);
            return;
        }
        if (crossing + 1 == demo.passages)
            arrivals[active] = arrived->time;
        mover.passageFinished = true;
        mover.route.reset();
        mover.candidates = {};
        forcePeer.reset();
        waiting.hold.reset();
        regionalProof.reset();
        snapshot.reset();
        regions.retireExpired();
        if (++currentSlot < order.size() && order[currentSlot]) {
            stage = Stage::start;
        } else {
            finishPassage(std::move(nextDetail));
        }
    }
}

std::shared_ptr<const navigation_detail::PassageDetail>
RegionalPassage::Run::borrowNextDetail() const noexcept {
    const auto next = crossing + 1;
    return next < demo.passages && !regions.missingDetail(next + 1)
               ? regions.borrowResident(regions.detailRevision(next))
               : nullptr;
}

void RegionalPassage::Run::finishPassage(
    std::shared_ptr<const navigation_detail::PassageDetail> nextDetail) {
    if (++crossing == demo.passages) {
        phase = JourneyPhase::arrived;
        return;
    }
    plannedLegs = 0;
    for (auto& actor : actors)
        actor.passageFinished = false;
    planPassage();
    if (nextDetail) {
        // One transient lease bridges the terminal receipts to the first
        // acquisition of the next passage. No retained cache or extra tile
        // storage. Return the weak slot too if the preparation was refused.
        nextDetail.reset();
        regions.retireExpired();
    }
}

void RegionalPassage::Run::waitForDetail(SourceRevision missing) {
    const auto stopped = observe();
    if (group.regionalSlotBound()
        || !std::ranges::all_of(stopped,
                                [&](const MovementObservation& observation) {
                                    return !observation.owner
                                           && observation.state.velocity == Vec3{}
                                           && observation.time == stopped.front().time;
                                })
        || !std::ranges::all_of(slots, [](const auto& slot) {
               return slot.state() == CoordinationPermitState::idle;
           })) {
        refuse(MovementStatus::stale);
        return;
    }
    discardPlans();
    // O(G) retained observations for G members. Retire the previous suffix
    // before the new query; no frame polls the provider or adds clock backlog.
    for (auto& actor : actors) {
        std::pmr::vector<SearchPathStep> empty(&memory);
        actor.path.swap(empty);
        actor.pathBase = crossing * legsPerBody;
    }
    detailWait = DetailWait{missing, Observations(stopped.begin(), stopped.end(), &memory)};
    itineraryStatus = SearchStatus::missingData;
    problem = failed(MovementStatus::missingData);
    backlog = 0;
    phase = JourneyPhase::stopped;
}

Status RegionalPassage::Run::publishAvailability(SourceRevision missing) noexcept {
    if (phase != JourneyPhase::stopped || !detailWait || detailWait->missing != missing)
        return Status::stale;
    return demo.streaming ? regions.requestStreamedDetail(missing) : completeAvailability(missing);
}

Status RegionalPassage::Run::completeAvailability(SourceRevision missing) noexcept {
    const auto status = regions.publishDetail(missing);
    if (status == Status::ready) {
        for (auto& actor : actors)
            actor.topology.invalidate();
        detailWait->published = true;
    }
    return status;
}

bool RegionalPassage::Run::cancelDetailWait() noexcept {
    if (!detailWait || phase != JourneyPhase::stopped)
        return false;
    discardPlans();
    regions.cancelStreaming();
    detailWait.reset();
    detailCancelled = true;
    problem = {};
    phase = JourneyPhase::stopped;
    return true;
}

void RegionalPassage::Run::transfer() {
    const auto active = *order[currentSlot], peer = 1 - active;
    auto& mover = actors[active];
    auto& waiting = actors[peer];
    const auto before = observe();
    if (const auto& pending = mover.route->pending()) {
        transferReceipt(mover.host.reconcile(pending->execution(), pending->sequence(), physical));
        return;
    }
    const auto held = waiting.hold->engagement();
    auto populationResult = population(before, physical);
    if (!held || !populationResult.population) {
        refuse(physics.exhausted() ? MovementStatus::workLimit : MovementStatus::stale);
        return;
    }
    snapshot = std::move(populationResult.population);
    regionalProof.emplace(
        ForceRegionalPeerProof{*snapshot, options.separation, options.trackingError});
    const auto& peerObservation = before[peer];
    phasePeer.emplace(MovementPhasePeer{peerObservation.body,
                                        waiting.hold->executionRevision(),
                                        peerObservation.version,
                                        held->receiptSequence(),
                                        options.trackingError});
    forcePeer.emplace(ForcePermitPeer{waiting.host, *waiting.hold, peerObservation.source});
    const MovementPhasePermit permit{proof(active, passageEpoch()),
                                     snapshot->source()->description().revision,
                                     frameRevision,
                                     before[active].body,
                                     before[active].version,
                                     before[active].time,
                                     demo.phaseDuration,
                                     {&*phasePeer, 1}};
    const auto offered =
        coordination.offer(permit, mover.host, {&*forcePeer, 1}, physics, &*regionalProof);
    if (offered != MovementStatus::ready) {
        refuse(offered);
        return;
    }
    auto proposal = mover.route->proposeCoordinatedRegionalContinuation(before[active], permit);
    if (!proposal.command) {
        coordination.revoke(permit.revision);
        fail(proposal.update.report.problem);
        return;
    }
    if (crossing == demo.faultPassage && currentSlot == 0
        && delivery == RegionalPassageDelivery::revokeBeforeTransfer)
        coordination.revoke(permit.revision);
    const auto receipt = mover.host.submit(*proposal.command, physical);
    if (receipt.status == ExecutionReceiptStatus::applied && crossing == demo.faultPassage
        && currentSlot == 0 && delivery == RegionalPassageDelivery::unknownOnce) {
        ++unknownReceipts;
        transferReceipt({receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown});
        return;
    }
    transferReceipt(receipt);
}

void RegionalPassage::Run::transferReceipt(const ExecutionReceipt& receipt) {
    auto& mover = actors[*order[currentSlot]];
    lastTransfer = receipt.status;
    const auto settled = mover.route->acknowledge(receipt);
    if (settled.event == ExecutionEvent::awaitingReceipt)
        return;
    if (settled.event == ExecutionEvent::declined) {
        if (slots[*order[currentSlot]].state() == CoordinationPermitState::offered)
            coordination.revoke(proof(*order[currentSlot], passageEpoch()));
        problem = settled.report.problem;
        phase = JourneyPhase::stopping;
        stage = Stage::stopping;
        return;
    }
    if (settled.event != ExecutionEvent::began) {
        fail(settled.report.problem);
        return;
    }
    ++transfers;
    stage = Stage::traverse;
}

void RegionalPassage::Run::settleStop() {
    const auto active = *order[currentSlot];
    auto& mover = actors[active];
    auto& waiting = actors[1 - active];
    const auto stop = [&](Actor& actor, MovementExecution& execution) {
        execution.requestInterruption();
        auto proposal = execution.propose(actor.host.snapshot(), demo.physicalStep);
        if (!proposal.command || proposal.command->kind() != MovementCommandKind::interrupt)
            return false;
        const auto submitted = actor.host.submit(*proposal.command, physical);
        if (execution.acknowledge(submitted).event != ExecutionEvent::awaitingReceipt)
            return false;
        actor.host.safetyTick(demo.physicalStep, physical);
        const auto settled = actor.host.reconcile(
            proposal.command->execution(), proposal.command->sequence(), physical);
        return execution.acknowledge(settled).event == ExecutionEvent::interrupted;
    };
    if (!stop(mover, *mover.route) || !stop(waiting, *waiting.hold)) {
        refuse(MovementStatus::refused);
        return;
    }
    waiting.hold.reset();
    waiting.route.reset(); // This planned route has never owned its body.
    regionalProof.reset();
    snapshot.reset();
    regions.retireExpired();
    phase = JourneyPhase::stopped;
}

void RegionalPassage::Run::startFallback(ExecutionProblem issue) {
    if (stage != Stage::traverse) {
        fail(issue);
        return;
    }
    const auto peer = actors[1 - *order[currentSlot]].host.snapshot();
    const auto deadline = coordination.protectUntil(peer);
    if (!deadline || *deadline <= peer.time) {
        fail(issue);
        return;
    }
    brakeDuration = std::min(demo.maximumBrakeDuration, *deadline - peer.time);
    problem = issue;
    phase = JourneyPhase::stopping;
    stage = Stage::braking;
}

void RegionalPassage::Run::brakePair() {
    const auto active = *order[currentSlot];
    auto& mover = actors[active];
    auto& waiting = actors[1 - active];
    mover.route->requestInterruption();
    waiting.hold->requestInterruption();
    const auto travel = mover.route->propose(mover.host.snapshot(), demo.physicalStep);
    const auto hold = waiting.hold->propose(waiting.host.snapshot(), demo.physicalStep);
    WorkContext context{fallback, memory};
    const auto current = population(observe(), context);
    const auto stopped =
        travel.command && hold.command && current.population
            ? ForceGroup::stopRegionalPair(waiting.host,
                                           *hold.command,
                                           mover.host,
                                           *travel.command,
                                           coordination,
                                           *current.population,
                                           brakeDuration,
                                           scratch,
                                           fallback)
            : failed(fallback.exhausted() ? MovementStatus::workLimit : MovementStatus::stale);
    if (stopped.issue != ExecutionIssue::none) {
        lastStop = ExecutionReceiptStatus::declined;
        fail(stopped);
        return;
    }
    stage = Stage::stopReceipts;
    if (delivery == RegionalPassageDelivery::exhaustDuringPassage
        || (closedMember && !recoveryStops)) {
        lastStop = ExecutionReceiptStatus::unknown;
        ++unknownReceipts;
        mover.route->acknowledge({travel.command->execution(),
                                  travel.command->sequence(),
                                  ExecutionReceiptStatus::unknown});
        return;
    }
    reconcileStop();
}

void RegionalPassage::Run::reconcileStop() {
    const auto active = *order[currentSlot];
    auto& mover = actors[active];
    auto& waiting = actors[1 - active];
    const auto travel = mover.route->pending();
    const auto hold = waiting.hold->pending();
    if (!travel || !hold) {
        fail({ExecutionIssue::invalidReceipt});
        return;
    }
    WorkContext context{receiptWork, memory};
    const auto held = waiting.host.reconcile(hold->execution(), hold->sequence(), context);
    const auto moved = mover.host.reconcile(travel->execution(), travel->sequence(), context);
    if (held.status != ExecutionReceiptStatus::applied || !held.observation
        || moved.status != ExecutionReceiptStatus::applied || !moved.observation) {
        lastStop = ExecutionReceiptStatus::unknown;
        fail({ExecutionIssue::outcomeUnknown});
        return;
    }
    const auto waited = waiting.hold->acknowledge(held);
    const auto travelled = mover.route->acknowledge(moved);
    if (waited.event != ExecutionEvent::interrupted
        || travelled.event != ExecutionEvent::interrupted
        || !coordination.settleRegionalStop(*travel, *mover.route, receiptWork)) {
        fail({ExecutionIssue::invalidReceipt});
        return;
    }
    lastStop = ExecutionReceiptStatus::applied;
    forcePeer.reset();
    regionalProof.reset();
    snapshot.reset();
    if (closedMember && !recoveryStops) {
        resumeAfterClosure(active, *held.observation, *moved.observation);
        return;
    }
    waiting.hold.reset();
    waiting.route.reset();
    regions.retireExpired();
    phase = JourneyPhase::stopped;
}

void RegionalPassage::Run::resumeAfterClosure(std::size_t active,
                                              const MovementObservation& held,
                                              const MovementObservation& moved) {
    std::array<MovementObservation, pairMembers> stopped;
    stopped[active] = moved;
    stopped[1 - active] = held;
    actors[1 - active].route.reset(); // It was prepared but never engaged.
    prepareRecovery(stopped);
}

void RegionalPassage::Run::prepareRecovery(std::span<const MovementObservation> stopped) {
    recoveryPassage = crossing;
    recoveryStops.emplace(stopped.begin(), stopped.end(), &memory);
    for (std::size_t member = 0; member < actors.size(); ++member) {
        auto& actor = actors[member];
        actor.candidates = {};
        actor.hold.reset();
        actor.holdDetail.reset();
        if (actor.passageFinished)
            continue;
        const auto closed = closedPort(member);
        if (!closed && !physicalRecovery())
            actor.route.reset();
        const auto alternative =
            closed ? regions.alternateFrontier(member, crossing) : std::nullopt;
        const auto frontier =
            alternative.value_or(regions.point(member, crossing * legsPerBody + 1));
        if (!navigation.consume(actor.world.platforms.size())
            || (physicalRecovery() && !navigation.consume(actor.world.platforms.size()))) {
            discardPlans();
            refuse(MovementStatus::workLimit);
            return;
        }
        const auto region = actor.topology.replaceDeparture(crossing, alternative.has_value());
        const auto entry =
            physicalRecovery()
                ? actor.regions.resting(regions.point(member, crossing * legsPerBody))
                : stopped[member].state;
        actor.regions.replaceAnchors(region, entry, actor.regions.resting(frontier));
        // Release the previous summary before starting the replacement search.
        std::pmr::vector<SearchPathStep> empty(&memory);
        actor.path.swap(empty);
        actor.pathBase = crossing * legsPerBody;
    }
    regions.retireExpired();
    plannedLegs = 0;
    problem = {};
    phase = JourneyPhase::planning;
}

void RegionalPassage::Run::step() {
    if (jointSlot) {
        stepJoint();
        return;
    }
    switch (stage) {
        case Stage::start:
            startSlot();
            break;
        case Stage::approach:
        case Stage::traverse:
            tick();
            break;
        case Stage::transfer:
            transfer();
            break;
        case Stage::localTransition:
            refuse(MovementStatus::unsupported);
            break;
        case Stage::stopping:
            settleStop();
            break;
        case Stage::braking:
            brakePair();
            break;
        case Stage::stopReceipts:
            reconcileStop();
            break;
    }
}

void RegionalPassage::Run::advance(double elapsed) {
    try {
        if (const auto response = regions.advanceStreaming(); response && detailWait) {
            const auto status =
                *response == Status::ready ? completeAvailability(detailWait->missing) : *response;
            if (status != Status::ready) {
                NavigationReport refused{};
                refused.problem.source = status;
                fail(refinementFailure(refused));
                return;
            }
        }
        if (phase == JourneyPhase::idle)
            plan();
        else if (phase == JourneyPhase::stopped && detailWait && detailWait->published) {
            phase = JourneyPhase::planning;
            problem = {};
        } else if (phase == JourneyPhase::planning)
            planItineraries();
        const auto previousUnknown = unknownReceipts;
        if (running()
            && !advanceFrameClock(
                elapsed,
                profile,
                backlog,
                [this, previousUnknown] {
                    return running() && unknownReceipts == previousUnknown
                           && (stage != Stage::braking || backlog >= brakeDuration);
                },
                [this] { return actors.front().host.snapshot().time; },
                [this] { step(); }))
            refuse(MovementStatus::numericRange);
    } catch (const std::bad_alloc&) {
        if (phase == JourneyPhase::executing && jointSlot) {
            rejectJoint(failed(MovementStatus::allocationFailure));
            return;
        }
        if (phase == JourneyPhase::planning)
            discardPlans();
        refuse(MovementStatus::allocationFailure);
    } catch (...) {
        if (phase == JourneyPhase::executing && jointSlot) {
            rejectJoint(failed(MovementStatus::callbackFailure));
            return;
        }
        if (phase == JourneyPhase::planning)
            discardPlans();
        refuse(MovementStatus::callbackFailure);
    }
}

RegionalPassage::RegionalPassage(const PreviewScene& scene,
                                 RegionalPassageSettings settings,
                                 CoordinatedJourneySettings coordination,
                                 RegionalPassageDelivery delivery,
                                 std::pmr::memory_resource& memory,
                                 const ExternalNeighborFeed* external)
    : run_(std::make_unique<Run>(
          scene, std::move(settings), std::move(coordination), delivery, memory, external)) {}
RegionalPassage::~RegionalPassage() = default;
void RegionalPassage::frame(double elapsed) {
    run_->advance(elapsed);
}
SearchSourceStatus RegionalPassage::publishAvailability(SourceRevision missing) noexcept {
    return run_->publishAvailability(missing);
}
bool RegionalPassage::requestCollisionEdit(SourceRevision expected, std::span<const Aabb> boxes) {
    return run_->requestCollisionEdit(expected, boxes);
}
bool RegionalPassage::request(JourneyAction action) noexcept {
    return action == JourneyAction::interrupt && run_->cancelDetailWait();
}
RegionalPassageReport RegionalPassage::passageReport() const noexcept {
    const auto& run = *run_;
    const auto held =
        run.group.regionalSlotBound() || std::ranges::any_of(run.slots, [](const auto& slot) {
            return slot.state() == CoordinationPermitState::committed
                   || slot.state() == CoordinationPermitState::retiring;
        });
    std::size_t summaryBytes{};
    for (const auto& actor : run.actors)
        summaryBytes += actor.path.capacity() * sizeof(SearchPathStep);
    const std::array arrivals{run.arrivals[0], run.arrivals[1]};
    const std::array observed{run.actors[0].host.snapshot(), run.actors[1].host.snapshot()};
    return {{run.order,
             arrivals,
             run.transfers,
             run.unknownReceipts,
             run.resident(),
             run.peakResident,
             run.lastTransfer,
             held,
             run.lastStop,
             run.fallback.used() + run.receiptWork.used(),
             run.crossing,
             summaryBytes,
             run.scratch.capacity(),
             run.regions.residentBytes(),
             run.regions.peakBytes(),
             run.regionalMemory.resident(),
             run.regionalMemory.peak(),
             run.regions.builds(),
             run.regions.hits(),
             run.regions.work(),
             run.indexMemory.resident(),
             run.indexMemory.peak(),
             run.indexWork,
             run.phase == JourneyPhase::stopped && run.detailWait
                 ? std::optional{run.detailWait->missing}
                 : std::nullopt,
             run.detailCancelled,
             run.regions.streamingReport()},
            run.phase,
            observed,
            run.navigation.used(),
            run.physics.used(),
            run.problem,
            run.recoveryStops
                ? std::optional{std::array{(*run.recoveryStops)[0], (*run.recoveryStops)[1]}}
                : std::nullopt,
            run.itineraryStatus,
            run.simultaneousPassages,
            run.peakPopulationBytes,
            run.neighborInputs.capacity() * sizeof(NeighborObservation),
            run.calendarProof,
            run.admissionProof};
}
std::size_t RegionalPassage::memberCount() const noexcept {
    return run_->members;
}
std::optional<MovementObservation>
RegionalPassage::memberObservation(std::size_t member) const noexcept {
    return member < run_->members ? std::optional{run_->actors[member].host.snapshot()}
                                  : std::nullopt;
}
bool RegionalPassage::finished() const noexcept {
    const auto report = passageReport();
    if (run_->delivery == RegionalPassageDelivery::exhaustDuringPassage)
        return report.phase == JourneyPhase::stopped
               && report.lastStop == ExecutionReceiptStatus::applied;
    return run_->delivery == RegionalPassageDelivery::revokeBeforeTransfer
               ? report.phase == JourneyPhase::stopped
                     && report.lastTransfer == ExecutionReceiptStatus::declined
               : report.phase == JourneyPhase::arrived
                     && report.completedPassages == run_->demo.passages
                     && (run_->delivery != RegionalPassageDelivery::closeJointPort
                         || report.recoveryStops.has_value());
}
EditReport RegionalPassage::editReport() const noexcept {
    return {run_->editPhase, run_->editIssue, run_->revision()};
}
JourneyReport RegionalPassage::report() const noexcept {
    const auto detail = passageReport();
    return {.phase = detail.phase,
            .playing = run_->running(),
            .pending = detail.lastTransfer == ExecutionReceiptStatus::unknown
                       || detail.lastStop == ExecutionReceiptStatus::unknown,
            .navigationWork = detail.navigationWork,
            .physicalWork = detail.physicalWork,
            .backlog = run_->backlog,
            .problem = detail.phase != JourneyPhase::failed ? ""
                       : detail.itineraryStatus == SearchStatus::noPath
                           ? "Aucun itineraire regional apres fermeture"
                           : "Passage regional interrompu",
            .source = detail.missingDetail ? Status::missingData : Status::ready,
            .execution = detail.problem,
            .passage = static_cast<const RegionalPassageInspection&>(detail)};
}
JourneyView RegionalPassage::view() const noexcept {
    const auto guide = [this](std::size_t member) -> std::span<const PredictionSegment> {
        return run_->jointSlot || run_->order.back()
                   ? std::span<const PredictionSegment>(run_->guides[member])
                   : std::span<const PredictionSegment>{};
    };
    return {.observation = run_->actors[0].host.snapshot(),
            .prediction = guide(0),
            .companion = run_->actors[1].host.snapshot(),
            .companionPrediction = guide(1)};
}
const JourneySettings& RegionalPassage::settings() const noexcept {
    return run_->profile;
}
const NavigationConfiguration& RegionalPassage::configuration() const noexcept {
    return run_->config;
}
}
