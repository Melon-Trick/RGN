// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/regional_route.h>
#include "path_preparation.h"
#include "detail/frame.h"
#include "detail/source_preparation.h"
#include "../planning/movement/detail/source_frame.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

namespace rgn {
SmoothingPreparation NavigationBuilder::smooth(const SmoothingRegistry& registry,
                                               const MovementSequence& input,
                                               SmoothingPermissions permissions,
                                               MovementEndpointQueries* queries,
                                               SourceRevision revision,
                                               WorkBudget& work,
                                               std::pmr::memory_resource& memory) const {
    SmoothingPreparation result;
    if (busy_) {
        fault_ = true;
        result.report.status = MovementStatus::invalidInput;
        return result;
    }
    if (!configuration_ || !configuration_->values().smoothing || !world_ || !body_)
        return result;
    if (body_->value != input.request().body.value) {
        result.report.status = MovementStatus::invalidInput;
        return result;
    }
    busy_ = true;
    fault_ = false;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    result = navigation_detail::prepareSmoothing(
        *configuration_, registry, input, permissions, *world_, queries, revision, work, memory);
    NavigationProblem problem{};
    try {
        if (!fault_ && result.report.status == MovementStatus::ready) {
            navigation_detail::checkSmoothedRoute(
                *configuration_, input, result, *world_, work, memory);
            navigation_detail::require(
                result.sequence && result.sequence->sourceRevision() == world_->revision(),
                NavigationIssue::stale);
        }
    } catch (navigation_detail::Failure failure) {
        problem = failure.problem;
    } catch (const std::bad_alloc&) {
        problem.issue = NavigationIssue::allocationFailure;
    } catch (...) {
        problem.issue = NavigationIssue::callbackFailure;
    }
    if (fault_)
        problem = {NavigationIssue::invalidInput};
    if (problem.issue != NavigationIssue::none) {
        NavigationSmoothing refused;
        refused.report = result.report;
        navigation_detail::smoothingFailure(refused, problem);
        result.report = refused.report;
        result.sequence.reset();
    }
    result.report.configuration = configuration_->provenance().effective;
    return result;
}
SteeringEvaluation NavigationBuilder::steer(const SteeringRegistry& registry,
                                            std::span<const SteeringTerm> terms,
                                            const MovementState& observed,
                                            double interval,
                                            WorkBudget& work,
                                            std::pmr::memory_resource& memory,
                                            std::optional<SteeringEpoch> epoch) const noexcept {
    return evaluateSteering(registry, terms, nullptr, observed, interval, work, memory, epoch);
}
SteeringEvaluation
NavigationBuilder::composeSteering(const SteeringRegistry& registry,
                                   const SteeringRequest& composition,
                                   const MovementState& observed,
                                   double interval,
                                   WorkBudget& work,
                                   std::pmr::memory_resource& memory,
                                   std::optional<SteeringEpoch> epoch) const noexcept {
    return evaluateSteering(registry, {}, &composition, observed, interval, work, memory, epoch);
}
SteeringEvaluation
NavigationBuilder::evaluateSteering(const SteeringRegistry& registry,
                                    std::span<const SteeringTerm> terms,
                                    const SteeringRequest* composition,
                                    const MovementState& observed,
                                    double interval,
                                    WorkBudget& work,
                                    std::pmr::memory_resource& memory,
                                    std::optional<SteeringEpoch> epoch) const noexcept {
    if (busy_) {
        fault_ = true;
        return {SteeringStatus::invalidInput, {}};
    }
    if (!configuration_ || !configuration_->values().steering)
        return {SteeringStatus::invalidSettings, {}};
    busy_ = true;
    fault_ = false;
    const auto& settings = *configuration_->values().steering;
    auto result = [&]() -> SteeringEvaluation {
        const auto& choice = configuration_->values().steeringChoice;
        const auto* direct = composition ? std::get_if<SteeringComposition>(composition) : nullptr;
        if (!choice) {
            if (composition && !direct)
                return {SteeringStatus::invalidInput, {}};
            return direct ? registry.compose(
                                *direct, observed, interval, settings, work, memory, epoch)
                          : registry.evaluate(
                                terms, observed, interval, settings, work, memory, epoch);
        }
        // A configured choice cannot be bypassed by supplying unrelated weighted terms.
        if (!composition)
            return {SteeringStatus::invalidInput, {}};
        auto bound = bindSteeringChoice(*choice, *composition, observed, work, epoch);
        if (!bound.composition) {
            SteeringEvaluation refused{bound.status, {}};
            refused.statistics.work = bound.work;
            refused.branch = bound.branch;
            return refused;
        }
        // N guard nodes and K supplied key characters: O(N + K) charged bind,
        // fixed inline snapshot, no allocation/key copy. Registry/refcount costs
        // are additional; all observations remain scoped to this evaluation.
        const auto intent = bound.composition->view();
        auto evaluated =
            registry.compose(intent, observed, interval, settings, work, memory, epoch);
        evaluated.statistics.work += bound.work;
        evaluated.branch = bound.branch;
        return evaluated;
    }();
    busy_ = false;
    if (fault_) {
        result.status = SteeringStatus::invalidInput;
        result.velocity.reset();
        result.angularVelocity.reset();
        result.passiveTranslation = false;
        result.terminalSpeedLimit.reset();
    }
    result.configuration = configuration_->provenance().effective;
    return result;
}
namespace {
using navigation_detail::Failure;
using navigation_detail::require;
using navigation_detail::sourceStatus;
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
class Plan final : public NavigationPlan {
public:
    struct StoppedDeparture {
        MovementObservation observation;
        SourceRevision previous;
        std::optional<PreparedMovementPhase> connector;
    };
    Plan(NavigationConfiguration configuration,
         MovementWorld& world,
         MovementSequenceRequest request,
         SourceRevision revision,
         WorkBudget& work,
         std::pmr::memory_resource& upstream)
        : configuration_(std::move(configuration)), world_(world), request_(request),
          revision_(revision), worldRevision_(world.revision()), work_(work), upstream_(upstream),
          pathMemory_(configuration_.values().maximumPathBytes, upstream), path_(&pathMemory_) {
        report_.phase = NavigationPhase::planning;
        report_.search.revision = revision;
        report_.controlBytes = sizeof(Plan);
    }
    const NavigationConfiguration& configuration() const noexcept override {
        return configuration_;
    }
    NavigationReport report() const noexcept override {
        return report_;
    }
    MovementLinkVisit inspectDepartureLinks(MovementLinkSink& sink,
                                            WorkContext& context) noexcept override {
        if (busy_) {
            fault_ = true;
            return {SearchSourceStatus::invalid};
        }
        if (cancelled_ || fault_)
            return {SearchSourceStatus::invalid};
        if (report_.phase != NavigationPhase::planning || !space_)
            return {SearchSourceStatus::unsupported};
        busy_ = true;
        Leave leave{busy_};
        const auto visited = space_->inspectLinks(start_, sink, context);
        return cancelled_ || fault_ ? MovementLinkVisit{SearchSourceStatus::invalid} : visited;
    }
    std::size_t regionalResidentBytes() const noexcept override {
        return regional_ ? regional_->residentBytes() : 0;
    }
    bool current() const noexcept {
        return world_.revision() == worldRevision_ && source_->revision() == sourceRevision_;
    }
    bool admissionCurrent() const noexcept {
        return world_.revision() == worldRevision_ && (!regional_ || regional_->current());
    }
    bool admitPreparedWorld() noexcept {
        if (!regional_ && !report_.partialRoute)
            return true;
        const bool current = admissionCurrent();
        if (current && !cancelled_ && !fault_)
            return true;
        report_.phase = cancelled_ ? NavigationPhase::cancelled : NavigationPhase::failed;
        report_.problem =
            cancelled_ ? NavigationProblem{}
            : fault_   ? NavigationProblem{NavigationIssue::invalidInput}
                       : NavigationProblem{NavigationIssue::stale, SearchSourceStatus::stale};
        report_.partialRoute.reset();
        sequence_.reset();
        retire();
        return false;
    }
    void health() {
        require(!cancelled_, NavigationIssue::invalidInput);
        require(!fault_, NavigationIssue::invalidInput);
        require(!work_.exhausted(), NavigationIssue::workLimit);
        require(current(), NavigationIssue::stale);
        require(!pathMemory_.exhausted(), NavigationIssue::memoryLimit);
        require(!pathMemory_.allocationFailed(), NavigationIssue::allocationFailure);
    }
    void retire() noexcept {
        query_.reset();
        space_.reset();
        generatedSourceOwner_.reset();
        source_ = nullptr;
        std::pmr::vector<SearchPathStep> empty(&pathMemory_);
        path_.swap(empty);
        if (!report_.partialRoute)
            partialGoal_.reset();
        if (report_.phase != NavigationPhase::ready) {
            smoothingTransfers_.reset();
            regional_.reset();
            retireDeparture();
        }
        accountControl();
    }
    NavigationReport advance(std::uint64_t maximum) override {
        return advanceImpl(maximum, nullptr);
    }
    NavigationReport advanceObserved(std::uint64_t maximum,
                                     MovementSearchObserver& observer) override {
        return advanceImpl(maximum, nullptr, &observer);
    }
    NavigationFrameReport advanceFrame(NavigationFrameLimits limits) override {
        if (busy_) {
            fault_ = true;
            return {};
        }
        navigation_detail::Frame frame(limits, &work_, false);
        const auto pending = [this] { return report_.phase == NavigationPhase::planning; };
        auto result = frame.run(upstream_, pending, [&] { advanceImpl(1, &frame); });
        result.validationPending = pending() && needsValidation();
        return result;
    }
    NavigationReport advanceImpl(std::uint64_t maximum,
                                 navigation_detail::Frame* frame,
                                 MovementSearchObserver* observer = nullptr) {
        if (busy_) {
            fault_ = true;
            return report_;
        }
        busy_ = true;
        Leave leave{busy_};
        if (report_.phase != NavigationPhase::planning)
            return report_;
        try {
            health();
            // A timed slice may already own a finished search. Resume the
            // physical pass without asking the solver for another expansion.
            if (report_.search.status == SearchStatus::inProgress && !(frame && frame->expired())) {
                report_.search = observer ? space_->advanceObserved(*query_, maximum, *observer)
                                          : query_->advance(maximum);
                health();
            }
            require(report_.search.revision == revision_, NavigationIssue::invalidInput);
            // Metadata callbacks may cancel even when the slice has expired.
            // Always reach the normal cancellation/retirement boundary below.
            require(!fault_ && !cancelled_, NavigationIssue::invalidInput);
            const bool defer = frame && needsValidation() && !frame->startValidation();
            if (!defer && report_.search.status == SearchStatus::found) {
                require(goal_.has_value(), NavigationIssue::path);
                assemble(navigation_detail::completePath(report_.search), *goal_, request_);
            } else if (!defer && report_.search.status != SearchStatus::inProgress
                       && !assemblePartial()) {
                report_.problem.issue = NavigationIssue::search;
                report_.phase = NavigationPhase::failed;
            }
            if (observer && report_.phase == NavigationPhase::ready) {
                observer->selected(path_);
                health();
            }
        } catch (Failure failure) {
            report_.problem = failure.problem;
            report_.phase = NavigationPhase::failed;
        } catch (const std::bad_alloc&) {
            report_.problem.issue = pathMemory_.exhausted() ? NavigationIssue::memoryLimit
                                                            : NavigationIssue::allocationFailure;
            report_.phase = NavigationPhase::failed;
        } catch (...) {
            report_.problem.issue = NavigationIssue::callbackFailure;
            report_.phase = NavigationPhase::failed;
        }
        report_.peakPathBytes = pathMemory_.peak();
        if (cancelled_) {
            report_.phase = NavigationPhase::cancelled;
            report_.problem = {};
            report_.partialRoute.reset();
            sequence_.reset();
        }
        if (report_.phase != NavigationPhase::planning)
            retire();
        return report_;
    }
    void cancel() noexcept override {
        cancelled_ = true;
        if (busy_)
            return;
        busy_ = true;
        Leave leave{busy_};
        if (report_.phase == NavigationPhase::planning || report_.phase == NavigationPhase::ready) {
            report_.phase = NavigationPhase::cancelled;
            report_.partialRoute.reset();
            sequence_.reset();
            retire();
        }
    }
    const MovementSequence* prepared() const noexcept override {
        return sequence_.get();
    }
    std::span<const MovementSourceLink> smoothingTransfers() const noexcept override {
        return smoothingTransfers_ ? std::span<const MovementSourceLink>(*smoothingTransfers_)
                                   : std::span<const MovementSourceLink>{};
    }
    NavigationSmoothing smooth(const SmoothingRegistry& registry,
                               SmoothingPermissions permissions,
                               SourceRevision revision,
                               WorkBudget& work) override {
        NavigationSmoothing result;
        if (busy_) {
            fault_ = true;
            navigation_detail::smoothingFailure(result, {NavigationIssue::invalidInput});
            return result;
        }
        if (report_.phase != NavigationPhase::ready || !sequence_) {
            navigation_detail::smoothingFailure(result, {NavigationIssue::invalidInput});
            return result;
        }
        if (report_.partialRoute || (departure_ && departure_->connector)) {
            navigation_detail::smoothingFailure(result, {NavigationIssue::unsupported});
            return result;
        }
        busy_ = true;
        Leave leave{busy_};
        bool stale = false;
        if (groundSurface_)
            permissions.ground = groundSurface_;
        else if (regional_ && regional_->corridorSurface())
            permissions.ground = regional_->corridorSurface();
        // Search/source have already retired. This operation owns a separate
        // grant; never dereference the retired source or renew planning work.
        result = navigation_detail::smoothPrepared(
            sequence_,
            report_.sequence,
            report_.smoothing,
            configuration_,
            world_,
            registry,
            permissions,
            revision,
            work,
            upstream_,
            [&] {
                require(!cancelled_ && !fault_, NavigationIssue::invalidInput);
                stale = !admissionCurrent();
                require(!stale, NavigationIssue::stale);
                require(!work.exhausted(), NavigationIssue::workLimit);
            },
            regional_.has_value());
        if (cancelled_ || fault_ || stale
            || (result.committed && result.problem.issue != NavigationIssue::none)) {
            report_.phase = cancelled_ ? NavigationPhase::cancelled : NavigationPhase::failed;
            report_.problem = cancelled_ ? NavigationProblem{}
                              : fault_   ? NavigationProblem{NavigationIssue::invalidInput}
                                         : result.problem;
            sequence_.reset();
            regional_.reset();
            retireDeparture();
            if (cancelled_) {
                report_.phase = NavigationPhase::cancelled;
                report_.problem = {};
            } else if (fault_) {
                report_.phase = NavigationPhase::failed;
                report_.problem = {NavigationIssue::invalidInput};
            }
        }
        return result;
    }
    std::unique_ptr<MovementSequence> takeSequence() noexcept override {
        if (busy_) {
            fault_ = true;
            return {};
        }
        if (report_.phase != NavigationPhase::ready || regional_ || report_.partialRoute
            || !admitPreparedWorld())
            return {};
        return std::move(sequence_);
    }
    bool distinctIdentity(SourceRevision identity) const noexcept {
        return !departure_
               || (identity.identity && identity.revision
                   && identity.identity != departure_->previous.identity);
    }
    std::optional<MovementObservation> retireDeparture() noexcept {
        const auto observation = departure_ ? std::optional{departure_->observation} : std::nullopt;
        departure_.reset();
        accountControl();
        return observation;
    }
    void accountControl() noexcept {
        report_.controlBytes = sizeof(Plan) + (departure_ ? sizeof(StoppedDeparture) : 0)
                               + (partialGoal_ ? sizeof(PartialGoal) : 0);
    }
    std::optional<MovementExecution> execution(SourceRevision identity) override {
        if (busy_) {
            fault_ = true;
            return {};
        }
        if (report_.phase != NavigationPhase::ready || !sequence_ || !distinctIdentity(identity)
            || navigation_detail::requiresFollowingPolicy(configuration_.values()))
            return {};
        busy_ = true;
        Leave leave{busy_};
        if (!admitPreparedWorld())
            return {};
        auto partialGoal = std::move(partialGoal_);
        const auto departure = retireDeparture();
        return std::optional<MovementExecution>(std::in_place,
                                                std::move(sequence_),
                                                world_,
                                                nullptr,
                                                configuration_.values().execution,
                                                configuration_.values().checks,
                                                identity,
                                                work_,
                                                upstream_,
                                                std::shared_ptr<const MovementPhasePolicy>{},
                                                std::exchange(regional_, std::nullopt),
                                                departure,
                                                std::move(partialGoal));
    }
    bool execution(std::optional<MovementExecution>& destination,
                   SourceRevision identity) override {
        return execution(destination, identity, work_);
    }
    bool execution(std::optional<MovementExecution>& destination,
                   SourceRevision identity,
                   WorkBudget& executionWork) override {
        if (busy_) {
            fault_ = true;
            return false;
        }
        if (destination || report_.phase != NavigationPhase::ready || !sequence_
            || !distinctIdentity(identity)
            || navigation_detail::requiresFollowingPolicy(configuration_.values()))
            return false;
        busy_ = true;
        Leave leave{busy_};
        if (!admitPreparedWorld())
            return false;
        auto partialGoal = std::move(partialGoal_);
        const auto departure = retireDeparture();
        destination.emplace(std::move(sequence_),
                            world_,
                            nullptr,
                            configuration_.values().execution,
                            configuration_.values().checks,
                            identity,
                            executionWork,
                            upstream_,
                            std::shared_ptr<const MovementPhasePolicy>{},
                            std::exchange(regional_, std::nullopt),
                            departure,
                            std::move(partialGoal));
        return true;
    }
    MovementStatus stageRegional(MovementExecution& destination,
                                 SourceRevision permit,
                                 std::size_t maximumRegionalBytes) override {
        return stageRegionalImpl(destination, permit, maximumRegionalBytes, false);
    }
    MovementStatus stageCoordinatedRegional(MovementExecution& destination,
                                            SourceRevision permit,
                                            std::size_t maximumRegionalBytes) override {
        return stageRegionalImpl(destination, permit, maximumRegionalBytes, true);
    }
    MovementStatus stageRegionalImpl(MovementExecution& destination,
                                     SourceRevision permit,
                                     std::size_t maximumRegionalBytes,
                                     bool coordinationRequired) {
        if (busy_) {
            fault_ = true;
            return MovementStatus::refused;
        }
        if (report_.phase != NavigationPhase::ready || !sequence_)
            return MovementStatus::refused;
        if (!regional_ || departure_
            || navigation_detail::requiresFollowingPolicy(configuration_.values()))
            return MovementStatus::unsupported;
        busy_ = true;
        Leave leave{busy_};
        if (!admitPreparedWorld())
            return report_.problem.issue == NavigationIssue::stale ? MovementStatus::stale
                                                                   : MovementStatus::refused;
        const auto status = stageRegionalExecution(destination,
                                                   sequence_,
                                                   regional_,
                                                   world_,
                                                   permit,
                                                   maximumRegionalBytes,
                                                   coordinationRequired);
        if (status == MovementStatus::ready && (cancelled_ || fault_))
            destination.requestInterruption();
        return status;
    }
    NavigationAdmission follow(std::optional<MovementExecution>& destination,
                               SourceRevision identity,
                               NavigationFollowingInput input,
                               WorkBudget& preparationWork) override {
        NavigationAdmission result{NavigationAdmissionStatus::refused, {}};
        if (busy_) {
            fault_ = true;
            result.problem.issue = NavigationIssue::invalidInput;
            return result;
        }
        if (destination) {
            result.status = NavigationAdmissionStatus::authorityUnresolved;
            return result;
        }
        if (report_.phase != NavigationPhase::ready || !sequence_) {
            result.status = NavigationAdmissionStatus::notReady;
            return result;
        }
        if (report_.partialRoute || (departure_ && regional_)) {
            result.problem.issue = NavigationIssue::unsupported;
            return result;
        }
        if (!distinctIdentity(identity)) {
            result.problem.issue = NavigationIssue::invalidInput;
            return result;
        }
        busy_ = true;
        Leave leave{busy_};
        bool stale = false;
        const auto guard = [&] {
            require(!cancelled_ && !fault_, NavigationIssue::invalidInput);
            stale = !admissionCurrent();
            require(!stale, NavigationIssue::stale);
            require(!work_.exhausted(), NavigationIssue::workLimit);
            require(!preparationWork.exhausted(), NavigationIssue::workLimit);
        };
        { // Retire every uncommitted policy BEFORE the final owner guards.
            try {
                guard();
                auto prepared = navigation_detail::prepareFollowing(
                    configuration_, *sequence_, input, world_, preparationWork, upstream_);
                result.following =
                    navigation_detail::followingReport(configuration_, *sequence_, input, prepared);
                guard();
                result.problem =
                    navigation_detail::movementProblem(prepared.status, MovementRefusal::none);
                if (prepared.status == MovementStatus::ready) {
                    require(bool(prepared.policy), NavigationIssue::invalidInput);
                    destination.emplace(std::move(sequence_),
                                        world_,
                                        nullptr,
                                        configuration_.values().execution,
                                        configuration_.values().checks,
                                        identity,
                                        work_,
                                        upstream_,
                                        std::move(prepared.policy),
                                        std::exchange(regional_, std::nullopt),
                                        retireDeparture());
                    result.committed = true;
                    result.status = NavigationAdmissionStatus::ready;
                }
            } catch (Failure failure) {
                result.problem = failure.problem;
            } catch (const std::bad_alloc&) {
                result.problem.issue = NavigationIssue::allocationFailure;
            } catch (...) {
                result.problem.issue = NavigationIssue::callbackFailure;
            }
        }
        input.registry.reset(); // Retire an uncommitted last setup owner while still guarded.
        try {
            guard();
        } catch (Failure failure) {
            result.problem = failure.problem;
            result.status = NavigationAdmissionStatus::refused;
        }
        if (cancelled_ || fault_ || stale) {
            report_.phase = cancelled_ ? NavigationPhase::cancelled : NavigationPhase::failed;
            report_.problem = cancelled_ ? NavigationProblem{}
                              : fault_   ? NavigationProblem{NavigationIssue::invalidInput}
                                         : NavigationProblem{NavigationIssue::stale};
            sequence_.reset();
            regional_.reset();
            if (result.committed)
                destination->requestInterruption();
            if (cancelled_) {
                report_.phase = NavigationPhase::cancelled;
                report_.problem = {};
            }
            result.status = NavigationAdmissionStatus::refused;
        }
        return result;
    }
    bool needsValidation() const noexcept {
        const auto& settings = configuration_.values();
        return report_.search.status == SearchStatus::found
               || (settings.partialRoute
                   && navigation_detail::allowsPartialRoute(settings.partialRoute->mode,
                                                            report_.search.status));
    }
    bool assemblePartial() {
        const auto& settings = configuration_.values();
        if (!needsValidation())
            return false;
        require(partialGoal_ && !navigation_detail::requiresFollowingPolicy(settings),
                NavigationIssue::unsupported);
        const auto& partial = *settings.partialRoute;
        const auto cause = report_.search.status;
        if (configuration_.hasMovements()) {
            navigation_detail::requireRegionalPhase(
                configuration_, partial.hold, partial.holdDuration, work_);
            health();
        }
        navigation_detail::PartialRouteSelector selector(*source_,
                                                         world_,
                                                         request_,
                                                         partial,
                                                         settings.checks,
                                                         settings.sequence.maximumScratchBytes);
        const auto selected = query_->selectPrefix(selector);
        health();
        report_.search = query_->report();
        require(report_.search.revision == revision_ && report_.search.status == cause,
                NavigationIssue::invalidInput);
        if (selected.status == SearchSourceStatus::unsupported)
            return false;
        navigation_detail::routeStatus(selected.status);
        if (!selected.terminal)
            return false;
        const auto stop = selector.accepted(*selected.terminal);
        require(stop.has_value(), NavigationIssue::path);
        assemble({revision_, selected.pathSize, selected.cost},
                 *selected.terminal,
                 {request_.initial, *stop, request_.body},
                 &partial);
        report_.partialRoute =
            NavigationPartialRoute{request_.terminal, *stop, cause, selected.cost};
        partialGoal_->common = request_.terminal;
        return true;
    }
    void assemble(navigation_detail::PathOutline outline,
                  SearchState endpoint,
                  const MovementSequenceRequest& request,
                  const NavigationPartialSettings* partial = nullptr) {
        const auto& settings = configuration_.values();
        static_cast<void>(navigation_detail::pathTransitions(outline.size, settings));
        require(outline.size <= path_.max_size(), NavigationIssue::path);
        path_.resize(outline.size);
        const auto copied = partial ? query_->copyPrefix(path_) : query_->copyPath(path_);
        health();
        require(copied == SearchCopyStatus::copied, NavigationIssue::path);
        if (partial) {
            const auto search = query_->report();
            require(search.revision == outline.revision && search.status == report_.search.status,
                    NavigationIssue::invalidInput);
            report_.search = search;
        }
        query_.reset();
        auto prepared = navigation_detail::preparePath(
            path_,
            outline,
            start_,
            endpoint,
            *space_,
            world_,
            request,
            revision_,
            settings,
            work_,
            upstream_,
            [this] { health(); },
            departure_ && departure_->connector ? &*departure_->connector : nullptr,
            regional_ && configuration_.hasMovements() ? &configuration_ : nullptr,
            partial);
        report_.sequence = prepared.statistics;
        report_.peakAssemblyBytes = prepared.peakScratchBytes;
        health();
        if (prepared.problem.issue != NavigationIssue::none)
            throw Failure{prepared.problem};
        sequence_ = std::move(prepared.sequence);
        report_.phase = NavigationPhase::ready;
    }
    // Owners precede borrowers: generated sources and prepared data die first.
    // Transferred execution STILL borrows its world/PMR/grant; keep their root
    // alive separately or keep this plan alive through execution, as documented.
    std::shared_ptr<MovementWorld> worldOwner_;
    std::shared_ptr<const GroundMesh> meshOwner_;
    std::optional<GroundCorridorSurface> groundSurface_;
    std::shared_ptr<GroundStateSampler> samplerOwner_;
    std::shared_ptr<const Volume> volumeOwner_;
    std::shared_ptr<MovementSource> sourceOwner_;
    std::optional<RegionalMovementWindow> regional_;
    NavigationConfiguration configuration_;
    MovementWorld& world_;
    MovementSequenceRequest request_;
    SourceRevision revision_, worldRevision_, sourceRevision_{};
    SearchState start_{};
    std::optional<SearchState> goal_;
    WorkBudget& work_;
    std::pmr::memory_resource& upstream_;
    QuotaResource pathMemory_;
    std::pmr::vector<SearchPathStep> path_;
    std::shared_ptr<MovementSource> generatedSourceOwner_;
    std::shared_ptr<const std::pmr::vector<MovementSourceLink>> smoothingTransfers_;
    MovementSource* source_{};
    std::optional<MovementSearchSpace> space_;
    std::unique_ptr<SearchQuery> query_;
    std::unique_ptr<MovementSequence> sequence_;
    std::unique_ptr<StoppedDeparture> departure_;
    std::shared_ptr<PartialGoal> partialGoal_;
    NavigationReport report_{};
    bool busy_{}, fault_{}, cancelled_{};
};
} // namespace
MovementStatus NavigationPlan::stageRegionalExecution(MovementExecution& destination,
                                                      std::unique_ptr<MovementSequence>& sequence,
                                                      std::optional<RegionalMovementWindow>& window,
                                                      const MovementWorld& world,
                                                      SourceRevision permit,
                                                      std::size_t maximumRegionalBytes,
                                                      bool coordinationRequired) {
    return destination.stageRegional(
        sequence, window, world, permit, maximumRegionalBytes, coordinationRequired);
}
NavigationBuilder& NavigationBuilder::body(MovementBody body, MovementWorld& world) noexcept {
    if (!configuring())
        return *this;
    body_ = body;
    world_ = &world;
    worldOwner_.reset();
    return *this;
}
NavigationBuilder& NavigationBuilder::body(MovementBody body,
                                           std::shared_ptr<MovementWorld> world) noexcept {
    if (!configuring())
        return *this;
    body_ = body;
    worldOwner_ = std::move(world);
    world_ = worldOwner_.get();
    return *this;
}
NavigationBuilder& NavigationBuilder::planning(std::shared_ptr<MovementWorld> snapshot) noexcept {
    if (!configuring())
        return *this;
    snapshot_ = std::move(snapshot);
    return *this;
}
NavigationBuilder& NavigationBuilder::configuration(const NavigationConfiguration& value) noexcept {
    if (!configuring())
        return *this;
    busy_ = true;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    configuration_ = value;
    return *this;
}
NavigationBuilder& NavigationBuilder::selectSearch(
    const SearchRegistry* search,
    const IncrementalSearchRegistry* incremental,
    std::shared_ptr<const SearchRegistry> searchOwner,
    std::shared_ptr<const IncrementalSearchRegistry> incrementalOwner) noexcept {
    if (!configuring())
        return *this;
    busy_ = true;
    Leave leave{busy_};
    // O(1) pins/publication. Retire old factories only after the full pair is
    // installed and under the same guard. Factory/model destructor costs excluded.
    auto previousSearch = std::move(searchOwner_);
    auto previousIncremental = std::move(incrementalOwner_);
    search_ = search;
    incremental_ = incremental;
    searchOwner_ = std::move(searchOwner);
    incrementalOwner_ = std::move(incrementalOwner);
    return *this;
}
NavigationBuilder& NavigationBuilder::search(const SearchRegistry& value) noexcept {
    return selectSearch(&value, nullptr, {}, {});
}
NavigationBuilder& NavigationBuilder::search(const IncrementalSearchRegistry& value) noexcept {
    return selectSearch(nullptr, &value, {}, {});
}
NavigationBuilder& NavigationBuilder::search(std::shared_ptr<const SearchRegistry> value) noexcept {
    const auto* pointer = value.get();
    return selectSearch(pointer, nullptr, std::move(value), {});
}
NavigationBuilder&
NavigationBuilder::search(std::shared_ptr<const IncrementalSearchRegistry> value) noexcept {
    const auto* pointer = value.get();
    return selectSearch(nullptr, pointer, {}, std::move(value));
}
NavigationBuilder&
NavigationBuilder::repair(std::shared_ptr<const IncrementalSearchRegistry> value) noexcept {
    const auto* pointer = value.get();
    return selectSearch(search_, pointer, searchOwner_, std::move(value));
}
NavigationBuilder& NavigationBuilder::movements(std::span<const MovementChoice> value) noexcept {
    if (!configuring())
        return *this;
    choices_ = value;
    movementsSelected_ = true;
    return *this;
}
NavigationBuilder& NavigationBuilder::ground(const GroundMesh& mesh,
                                             GroundStateSampler& sampler,
                                             GroundMovementSettings settings,
                                             GroundMovementLimits limits) noexcept {
    if (!configuring())
        return *this;
    ground_ = GroundInput{&mesh, &sampler, settings, limits};
    composition_.reset();
    volume_.reset();
    source_.reset();
    meshOwner_.reset();
    samplerOwner_.reset();
    volumeOwner_.reset();
    sourceOwner_.reset();
    return *this;
}
NavigationBuilder& NavigationBuilder::ground(std::shared_ptr<const GroundMesh> mesh,
                                             std::shared_ptr<GroundStateSampler> sampler,
                                             GroundMovementSettings settings,
                                             GroundMovementLimits limits) noexcept {
    if (!configuring())
        return *this;
    ground_ = GroundInput{mesh.get(), sampler.get(), settings, limits};
    composition_.reset();
    volume_.reset();
    source_.reset();
    meshOwner_ = std::move(mesh);
    samplerOwner_ = std::move(sampler);
    volumeOwner_.reset();
    sourceOwner_.reset();
    return *this;
}
NavigationBuilder& NavigationBuilder::volume(const Volume& volume,
                                             std::span<const VolumeMovementVariant> variants,
                                             VolumeMovementLimits limits) noexcept {
    if (!configuring())
        return *this;
    volume_ = VolumeInput{&volume, variants, limits};
    composition_.reset();
    ground_.reset();
    source_.reset();
    meshOwner_.reset();
    samplerOwner_.reset();
    volumeOwner_.reset();
    sourceOwner_.reset();
    return *this;
}
NavigationBuilder& NavigationBuilder::volume(std::shared_ptr<const Volume> volume,
                                             std::span<const VolumeMovementVariant> variants,
                                             VolumeMovementLimits limits) noexcept {
    if (!configuring())
        return *this;
    volume_ = VolumeInput{volume.get(), variants, limits};
    composition_.reset();
    ground_.reset();
    source_.reset();
    volumeOwner_ = std::move(volume);
    meshOwner_.reset();
    samplerOwner_.reset();
    sourceOwner_.reset();
    return *this;
}
NavigationBuilder& NavigationBuilder::source(MovementSource& source,
                                             SearchState initial,
                                             SearchState terminal) noexcept {
    if (!configuring())
        return *this;
    source_ = SourceInput{&source, initial, terminal};
    composition_.reset();
    ground_.reset();
    volume_.reset();
    meshOwner_.reset();
    samplerOwner_.reset();
    volumeOwner_.reset();
    sourceOwner_.reset();
    return *this;
}
NavigationBuilder& NavigationBuilder::source(std::shared_ptr<MovementSource> source,
                                             SearchState initial,
                                             SearchState terminal) noexcept {
    if (!configuring())
        return *this;
    source_ = SourceInput{source.get(), initial, terminal};
    composition_.reset();
    ground_.reset();
    volume_.reset();
    sourceOwner_ = std::move(source);
    meshOwner_.reset();
    samplerOwner_.reset();
    volumeOwner_.reset();
    return *this;
}
NavigationBuild NavigationBuilder::build(MovementState initial,
                                         MovementState terminal,
                                         SourceRevision revision,
                                         WorkBudget& work,
                                         std::pmr::memory_resource& upstream) const {
    return buildStatic(initial, terminal, revision, work, upstream, {});
}
// Per-opening composition only, not a durable builder capture or runtime owner.
// O(1) stack/retains for fixed setup descriptors and profile/world snapshots;
// provider generation, search, PMR and last-owner retirement costs are separate.
struct NavigationBuilder::AgentScope {
public:
    enum class Kind {
        plan,
        repair,
        ranking
    };
    AgentScope(const NavigationBuilder& owner, const AgentPlanRequest& request, Kind kind) noexcept
        : owner_(owner) {
        if (owner_.busy_) {
            owner_.fault_ = true;
            problem_.issue = NavigationIssue::invalidInput;
            return;
        }
        owner_.busy_ = true;
        entered_ = true;
        const bool ranking = kind == Kind::ranking;
        const bool repair = kind == Kind::repair;
        const bool endpoints = ranking ? request.initial_ && !request.goal_ && !request.stopped_
                                       : (request.initial_ || request.stopped_) && request.goal_;
        if (owner_.fault_ || !endpoints
            || (owner_.body_ && owner_.body_->value != request.body_.value)) {
            problem_.issue = NavigationIssue::invalidInput;
            return;
        }
        if (request.stopped_ && request.stopped_->problem.issue != NavigationIssue::none) {
            problem_ = request.stopped_->problem;
            return;
        }
        if ((request.current_ && !*request.current_)
            || (request.snapshot_ && !*request.snapshot_)) {
            problem_.issue = NavigationIssue::invalidSettings;
            return;
        }
        if (!repair && request.snapshot_) {
            problem_.issue = NavigationIssue::unsupported;
            return;
        }
        initial_ = request.initial_ ? request.initial_->state : request.stopped_->observation.state;
        terminal_ = ranking ? initial_ : request.goal_->state;
        configured_.emplace(owner_);
        configured_->busy_ = false;
        if (request.initial_ && request.initial_->domain) {
            problem_.issue = selectDomain(*request.initial_->domain, true);
            if (problem_.issue != NavigationIssue::none)
                return;
        }
        if (!ranking && request.goal_->domain) {
            problem_.issue = selectDomain(*request.goal_->domain, false);
            if (problem_.issue != NavigationIssue::none)
                return;
        }
        if (request.stopped_ && request.stopped_->partialGoal) {
            const auto& goal = *request.stopped_->partialGoal;
            if (terminal_ != goal.local || request.goal_->domain != goal.domain) {
                problem_.issue = NavigationIssue::invalidInput;
                return;
            }
            auto common = terminal_;
            if (configured_->composition_ && goal.domain == NavigationSourceDomain::volume) {
                const auto& frame = *configured_->composition_->volume;
                if (!movement_detail::validSourceFrame(frame.translation,
                                                       frame.rotation,
                                                       frame.maximumPositionRoundTripError,
                                                       frame.maximumVelocityRoundTripError)) {
                    problem_.issue = NavigationIssue::invalidSettings;
                    return;
                }
                const auto transported =
                    movement_detail::toCommonFrame(common,
                                                   frame.translation,
                                                   frame.rotation,
                                                   frame.maximumPositionRoundTripError,
                                                   frame.maximumVelocityRoundTripError);
                if (transported != SearchSourceStatus::ready) {
                    problem_ = {NavigationIssue::source, transported};
                    return;
                }
            }
            if (common != goal.common) {
                problem_ = {NavigationIssue::stale, SearchSourceStatus::stale};
                return;
            }
        }
        if (request.profile_) {
            const auto& profile = *request.profile_;
            if (repair && profile.repair
                && profile.repair->values().routingDomains
                       != profile.configuration.values().routingDomains) {
                problem_.issue = NavigationIssue::invalidSettings;
                return;
            }
            if (repair && !profile.repair && !profile.configuration.values().incremental) {
                problem_.issue = NavigationIssue::unsupported;
                return;
            }
            configured_->configuration(repair && profile.repair ? *profile.repair
                                                                : profile.configuration);
        }
        if (request.current_)
            configured_->body(request.body_, *request.current_);
        if (request.snapshot_)
            configured_->planning(*request.snapshot_);
        if (request.stopped_ && !request.initial_ && configured_->composition_
            && configured_->composition_->initialDomain == NavigationSourceDomain::volume) {
            problem_.issue = NavigationIssue::unsupported;
            return;
        }
        if (request.stopped_) {
            const auto& input = *request.stopped_;
            stopped_.emplace(StoppedDeparture{input.observation,
                                              input.previousExecution,
                                              input.connector ? input.connector->model : nullptr,
                                              input.connector ? input.connector->duration : 0});
        }
    }
    ~AgentScope() {
        // Retire local pins under the original owner's guard. No object that
        // survives return borrows this copied builder.
        stopped_.reset();
        configured_.reset();
        if (entered_)
            owner_.busy_ = false;
    }
    NavigationProblem problem() const noexcept {
        return problem_;
    }
    NavigationBuilder& builder() noexcept {
        return *configured_;
    }
    MovementState initial() const noexcept {
        return initial_;
    }
    MovementState terminal() const noexcept {
        return terminal_;
    }
    const StoppedDeparture* stopped() const noexcept {
        return stopped_ ? &*stopped_ : nullptr;
    }
    NavigationProblem prepareStop(bool session, WorkBudget& work) const noexcept {
        if (!stopped_)
            return {};
        const auto& builder = *configured_;
        if (!builder.world_ || (builder.worldOwner_ && builder.worldOwner_.use_count() == 0)
            || (session && (!builder.snapshot_ || builder.snapshot_.use_count() == 0)))
            return {NavigationIssue::invalidSettings};
        if (builder.world_->revision() != stopped_->observation.source
            || (session && builder.snapshot_->revision() != stopped_->observation.source))
            return {NavigationIssue::stale, SearchSourceStatus::stale};
        if (owner_.fault_)
            return {NavigationIssue::invalidInput};
        if (!work.consume(1))
            return {NavigationIssue::workLimit};
        return {};
    }
    NavigationProblem finish() noexcept {
        stopped_.reset();
        configured_.reset();
        if (owner_.fault_)
            problem_.issue = NavigationIssue::invalidInput;
        return problem_;
    }

private:
    NavigationIssue selectDomain(NavigationSourceDomain domain, bool initial) noexcept {
        // O(1) per endpoint. Change only the local descriptor, sharing the
        // captured tables and owners. Source preparation still owns anchors,
        // transforms, validation, and their work and memory charges.
        auto& builder = *configured_;
        auto& composition = builder.composition_;
        bool available;
        switch (domain) {
            case NavigationSourceDomain::ground:
                available = composition ? bool(composition->ground) : bool(builder.ground_);
                break;
            case NavigationSourceDomain::volume:
                available = composition ? bool(composition->volume) : bool(builder.volume_);
                break;
            default:
                return NavigationIssue::invalidInput;
        }
        if (!available)
            return NavigationIssue::unsupported;
        if (composition) {
            auto& endpoint = initial ? composition->initialDomain : composition->terminalDomain;
            endpoint = domain;
        }
        return NavigationIssue::none;
    }

    const NavigationBuilder& owner_;
    std::optional<NavigationBuilder> configured_;
    std::optional<StoppedDeparture> stopped_;
    NavigationProblem problem_{};
    MovementState initial_{}, terminal_{};
    bool entered_{};
};
NavigationBuild NavigationBuilder::open(const AgentPlanRequest& request,
                                        SourceRevision revision,
                                        WorkBudget& work,
                                        std::pmr::memory_resource& upstream) const {
    AgentScope scope(*this, request, AgentScope::Kind::plan);
    if (scope.problem().issue != NavigationIssue::none)
        return {scope.problem(), {}};
    if (const auto problem = scope.prepareStop(false, work); problem.issue != NavigationIssue::none)
        return {problem, {}};
    auto result = scope.builder().buildStatic(
        scope.initial(), scope.terminal(), revision, work, upstream, std::nullopt, scope.stopped());
    if (const auto problem = scope.finish(); problem.issue != NavigationIssue::none) {
        result.plan.reset();
        result.problem = problem;
    }
    return result;
}
NavigationDestinationBuild
NavigationBuilder::rank(const AgentPlanRequest& request,
                        std::span<const NavigationDestination> candidates,
                        SourceRevision revision,
                        WorkBudget& work,
                        std::pmr::memory_resource& upstream) const {
    AgentScope scope(*this, request, AgentScope::Kind::ranking);
    if (scope.problem().issue != NavigationIssue::none)
        return {scope.problem(), {}};
    auto result =
        scope.builder().rankPrepared(scope.initial(), candidates, revision, work, upstream);
    if (const auto problem = scope.finish(); problem.issue != NavigationIssue::none) {
        result.ranking.reset();
        result.problem = problem;
    }
    return result;
}
NavigationSessionBuild NavigationBuilder::openSession(const AgentPlanRequest& request,
                                                      NavigationSessionRevisions revisions,
                                                      WorkBudget& work,
                                                      std::pmr::memory_resource& upstream) const {
    AgentScope scope(*this, request, AgentScope::Kind::repair);
    if (scope.problem().issue != NavigationIssue::none)
        return {scope.problem(), {}};
    if (const auto problem = scope.prepareStop(true, work); problem.issue != NavigationIssue::none)
        return {problem, {}};
    auto result = scope.builder().buildSessionImpl(
        scope.initial(), scope.terminal(), revisions, work, upstream, scope.stopped());
    if (const auto problem = scope.finish(); problem.issue != NavigationIssue::none) {
        result.session.reset();
        result.problem = problem;
    }
    return result;
}
NavigationBuild NavigationBuilder::buildRegional(RegionalMovementWindow window,
                                                 WorkBudget& work,
                                                 std::pmr::memory_resource& upstream) const {
    const auto revision = window.revision();
    if (!revision.identity)
        return {{NavigationIssue::invalidInput}, {}};
    const auto request = window.endpoints().request;
    return buildStatic(
        request.initial, request.terminal, revision, work, upstream, std::move(window));
}
NavigationBuild NavigationBuilder::buildStatic(MovementState initial,
                                               MovementState terminal,
                                               SourceRevision revision,
                                               WorkBudget& work,
                                               std::pmr::memory_resource& upstream,
                                               std::optional<RegionalMovementWindow> regional,
                                               const StoppedDeparture* departure,
                                               const RankedOpening* ranked) const {
    if (busy_) {
        fault_ = true;
        return {{NavigationIssue::invalidInput}, {}};
    }
    busy_ = true;
    Leave leave{busy_};
    std::optional<QuotaResource> scratch;
    try {
        require(!fault_, NavigationIssue::invalidInput);
        require(body_ && world_ && configuration_ && search_
                    && (ground_ || volume_ || composition_ || source_ || regional || ranked),
                NavigationIssue::invalidSettings);
        require(!regional || (!ground_ && !volume_ && !composition_ && !source_),
                NavigationIssue::invalidSettings);
        require(!source_
                    || configuration_->values().routingDomains
                           == NavigationRoutingDomains::groundAndVolume,
                NavigationIssue::unsupported);
        if (regional) {
            require(regional->bindRoutingDomains(configuration_->values().routingDomains),
                    NavigationIssue::unsupported);
            require(regional->usesMovementSelection(*configuration_), NavigationIssue::unsupported);
            require(regional->endpoints().request.body.value == body_->value,
                    NavigationIssue::invalidInput);
            if (!regional->current())
                sourceStatus(SearchSourceStatus::stale);
        }
        require((!worldOwner_ || worldOwner_.use_count() > 0)
                    && (!meshOwner_ || meshOwner_.use_count() > 0)
                    && (!samplerOwner_ || samplerOwner_.use_count() > 0)
                    && (!volumeOwner_ || volumeOwner_.use_count() > 0)
                    && (!sourceOwner_ || sourceOwner_.use_count() > 0),
                NavigationIssue::invalidSettings);
        // An advanced source owns its transitions/models already. Separate
        // choices cannot reconfigure it; reject instead of silently ignoring
        // even an explicit empty selection. Check before any source callback.
        const auto resolvedMovements = configuration_->hasMovements();
        require(!resolvedMovements || !movementsSelected_, NavigationIssue::invalidSettings);
        const bool advanced = source_ || regional;
        require(!advanced || !movementsSelected_, NavigationIssue::invalidSettings);
        require(!source_ || !resolvedMovements, NavigationIssue::unsupported);
        require(initial.position.finite() && initial.velocity.finite() && terminal.position.finite()
                    && terminal.velocity.finite(),
                NavigationIssue::invalidInput);
        require(!work.exhausted(), NavigationIssue::workLimit);
        if (ranked)
            require(world_->revision() == ranked->world
                        && ranked->source.source->revision() == ranked->graph,
                    NavigationIssue::stale);
        if (const auto& route = configuration_->values().routePreference)
            require(supportsMovementRoute(*route, *world_), NavigationIssue::unsupported);
        navigation_detail::requireFollowingWorld(configuration_->values(), *world_);
        auto plan = std::make_unique<Plan>(*configuration_,
                                           *world_,
                                           MovementSequenceRequest{initial, terminal, *body_},
                                           revision,
                                           work,
                                           upstream);
        plan->worldOwner_ = worldOwner_;
        plan->meshOwner_ = meshOwner_;
        plan->samplerOwner_ = samplerOwner_;
        plan->volumeOwner_ = volumeOwner_;
        plan->sourceOwner_ = sourceOwner_;
        require((!ground_ || (ground_->mesh && ground_->sampler)) && (!volume_ || volume_->volume)
                    && (!source_ || source_->source),
                NavigationIssue::invalidSettings);

        SearchState start{}, goal{};
        const auto& settings = plan->configuration_.values();
        if (ground_)
            plan->groundSurface_ =
                GroundCorridorSurface{ground_->mesh, ground_->settings.maximumProjectionDistance};
        else if (settings.smoothing && composition_ && composition_->ground
                 && (!composition_->volume
                     || settings.routingDomains == NavigationRoutingDomains::ground)) {
            const auto strategies = settings.smoothing->strategies();
            if (std::ranges::find(strategies, smoothingAlgorithms::groundFunnel)
                != strategies.end()) {
                // O(P) once over P configured passes, with O(1) metadata and
                // no mesh copy. Other composed plans retire the search mesh
                // with their generated source as usual.
                const auto& ground = *composition_->ground;
                plan->meshOwner_ = ground.mesh;
                plan->groundSurface_ = GroundCorridorSurface{
                    ground.mesh.get(), ground.settings.maximumProjectionDistance};
            }
        }
        using Goal = MovementSearchCoverage::Goal;
        MovementSearchCoverage coverage{};
        const bool allowPartial = !regional && !ranked && settings.partialRoute
                                  && settings.partialRoute->mode != NavigationPartialMode::disabled;
        if (allowPartial) {
            const auto domain = composition_ ? std::optional{composition_->terminalDomain}
                                : ground_    ? std::optional{NavigationSourceDomain::ground}
                                : volume_    ? std::optional{NavigationSourceDomain::volume}
                                             : std::nullopt;
            // O(1) fixed goal, one shared control when enabled. Copy the local
            // target before source preparation maps it. No graph/world is pinned.
            plan->partialGoal_ =
                std::make_shared<MovementExecution::PartialGoal>(terminal, terminal, domain);
            plan->accountControl();
        }
        coverage.skipIncompleteExpansions =
            allowPartial
            && navigation_detail::allowsPartialRoute(settings.partialRoute->mode,
                                                     SearchStatus::missingData);
        if (ground_ || volume_ || composition_ || ranked) {
            auto prepared =
                ranked ? ranked->source
                       : prepareSource(
                             initial, terminal, revision, work, upstream, nullptr, allowPartial);
            plan->report_.sourceResidentBytes = prepared.residentBytes;
            plan->report_.sourcePeakBytes = prepared.peakBytes;
            plan->report_.sourceControlBytes = prepared.controlBytes;
            plan->report_.sourceComposition = prepared.composition;
            plan->generatedSourceOwner_ = std::move(prepared.source);
            plan->smoothingTransfers_ = std::move(prepared.transfers);
            start = prepared.initial;
            goal = ranked ? ranked->goal : prepared.terminal;
            coverage.goal = prepared.goalCoverage;
            initial = prepared.initialState;
            terminal = prepared.terminalState;
            plan->request_ = {initial, terminal, *body_};
        } else if (regional) {
            plan->regional_ = std::move(regional);
            plan->source_ = &plan->regional_->source();
            const auto& endpoints = plan->regional_->endpoints();
            start = endpoints.initial;
            goal = endpoints.terminal;
        } else {
            plan->source_ = source_->source;
            start = source_->initial;
            goal = source_->terminal;
        }
        if (plan->generatedSourceOwner_)
            plan->source_ = plan->generatedSourceOwner_.get();
        plan->sourceRevision_ = plan->source_->revision();
        if (ranked)
            require(plan->sourceRevision_ == ranked->graph && plan->worldRevision_ == ranked->world,
                    NavigationIssue::stale);
        scratch.emplace(settings.sequence.maximumScratchBytes, upstream);
        WorkContext context{work, *scratch};
        const auto healthy = [&] {
            plan->health();
            require(!scratch->exhausted(), NavigationIssue::memoryLimit);
            require(!scratch->allocationFailed(), NavigationIssue::allocationFailure);
        };
        const auto from = plan->source_->state(start, context);
        healthy();
        sourceStatus(from.status);
        require(from.state && *from.state == initial, NavigationIssue::invalidInput);
        if (coverage.goal == Goal::available) {
            const auto to = plan->source_->state(goal, context);
            healthy();
            if (source_ && coverage.skipIncompleteExpansions
                && to.status == SearchSourceStatus::missingData) {
                coverage.goal = Goal::uncovered;
            } else {
                sourceStatus(to.status);
                if (ranked && to.state) {
                    terminal = *to.state;
                    plan->request_.terminal = terminal;
                }
                require(to.state && *to.state == terminal, NavigationIssue::invalidInput);
                plan->goal_ = goal;
            }
        }
        if (departure) {
            require(departure->observation.source == plan->worldRevision_, NavigationIssue::stale);
            require(!plan->regional_ || !navigation_detail::requiresFollowingPolicy(settings),
                    NavigationIssue::unsupported);
            require(work.consume(1), NavigationIssue::workLimit);
            Plan::StoppedDeparture stopped{
                departure->observation, departure->previousExecution, {}};
            if (departure->connectorModel) {
                // One optional connector reuses the physical preparer, under
                // the same work and scratch as endpoint lookup. O(1) owned
                // control; the model/world's own work and scratch are bounded
                // separately by the existing preparation checks.
                const auto prepared = prepareMovement(
                    *departure->connectorModel,
                    {departure->observation.state, initial, *body_, departure->connectorDuration},
                    *world_,
                    settings.checks,
                    work,
                    *scratch);
                healthy();
                if (prepared.status != MovementStatus::ready)
                    throw Failure{
                        navigation_detail::movementProblem(prepared.status, prepared.refusal)};
                require(bool(prepared.candidate), NavigationIssue::invalidInput);
                stopped.connector.emplace(PreparedMovementPhase{departure->connectorModel,
                                                                *prepared.candidate,
                                                                0,
                                                                departure->connectorDuration});
            } else if (departure->observation.state != initial) {
                throw Failure{navigation_detail::movementProblem(MovementStatus::unsupported,
                                                                 MovementRefusal::endpoint)};
            }
            plan->departure_ = std::make_unique<Plan::StoppedDeparture>(std::move(stopped));
            plan->accountControl();
        }
        plan->start_ = start;
        plan->space_.emplace(*plan->source_,
                             *world_,
                             goal,
                             settings.checks,
                             revision,
                             settings.routePreference,
                             coverage);
        auto created = search_->create(
            settings.strategy, *plan->space_, start, work, settings.search, upstream);
        plan->health();
        require(!fault_, NavigationIssue::invalidInput);
        if (created.status != SearchCreationStatus::ready)
            return {{NavigationIssue::strategy, SearchSourceStatus::ready, created.status}, {}};
        require(bool(created.query), NavigationIssue::invalidInput);
        plan->query_ = std::move(created.query);
        return {{}, std::move(plan)};
    } catch (Failure failure) {
        return {failure.problem, {}};
    } catch (const std::bad_alloc&) {
        return {{scratch && scratch->exhausted() ? NavigationIssue::memoryLimit
                                                 : NavigationIssue::allocationFailure},
                {}};
    } catch (...) {
        return {{NavigationIssue::callbackFailure}, {}};
    }
}
} // namespace rgn
