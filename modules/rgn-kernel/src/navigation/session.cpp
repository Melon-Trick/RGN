// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/planning/movement_graph.h>
#include "detail/stopped_observation.h"
#include "path_preparation.h"
#include "detail/frame.h"
#include "detail/source_preparation.h"
#include <array>

namespace rgn {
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
template <class T>
bool owned(const std::shared_ptr<T>& value) {
    return value && value.use_count() > 0;
}
bool terminal(ExecutionPhase p) {
    return p == ExecutionPhase::completed || p == ExecutionPhase::interrupted
           || p == ExecutionPhase::failed;
}
class Session final : public NavigationSession {
    friend class rgn::NavigationBuilder;
    struct StoppedDeparture {
        MovementObservation observation;
        std::optional<PreparedMovementPhase> connector;
        std::optional<SourceRevision> previousExecution{};
    };

public:
    Session(NavigationConfiguration config,
            std::shared_ptr<MovementWorld> current,
            MovementSequenceRequest request,
            NavigationSessionRevisions revisions,
            WorkBudget& work,
            std::pmr::memory_resource& upstream)
        : configuration_(std::move(config)), current_(std::move(current)), request_(request),
          revisions_(revisions), work_(&work), upstream_(upstream),
          pathMemory_(configuration_.values().maximumPathBytes, upstream), path_(&pathMemory_) {
        report_.phase = NavigationSessionPhase::planning;
        report_.source = revisions.source;
        report_.graphControlBytes = sizeof(MovementSearchGraph);
        report_.controlBytes = sizeof(Session);
    }
    std::span<const SearchState> sourcePorts() const noexcept override {
        return sourcePorts_;
    }
    const NavigationConfiguration& configuration() const noexcept override {
        return configuration_;
    }
    NavigationSessionReport report() const noexcept override {
        return report_;
    }
    void refresh() {
        if (query_)
            report_.search = query_->report();
        if (work_)
            report_.planningWork = work_->used();
        report_.peakPathBytes = pathMemory_.peak();
    }
    void clearPath() noexcept {
        std::pmr::vector<SearchPathStep> empty(&pathMemory_);
        path_.swap(empty);
    }
    void retireDeparture() noexcept {
        departure_.reset();
        report_.controlBytes = sizeof(Session);
    }
    void health() {
        require(!fault_ && !cancelled_, NavigationIssue::invalidInput);
        require(!work_->exhausted(), NavigationIssue::workLimit);
        require(source_->revision() == revisions_.source && graph_->revision() == revisions_.graph,
                NavigationIssue::stale);
        require(!pathMemory_.exhausted(), NavigationIssue::memoryLimit);
        require(!pathMemory_.allocationFailed(), NavigationIssue::allocationFailure);
    }
    void physical() {
        health();
        require(snapshot_->revision() == current_->revision(), NavigationIssue::stale);
    }
    void failed(NavigationProblem problem) {
        report_.problem = problem;
        report_.phase = NavigationSessionPhase::failed;
        sequence_.reset();
        retireDeparture();
        report_.stopConnectorCost.reset();
        clearPath();
    }
    void settle() {
        if (cancelled_) {
            if (query_) {
                query_->cancel();
                refresh();
                query_.reset();
                work_ = nullptr;
            }
            sequence_.reset();
            retireDeparture();
            report_.stopConnectorCost.reset();
            clearPath();
            report_.phase = NavigationSessionPhase::cancelled;
            report_.problem = {};
        } else if (fault_)
            failed({NavigationIssue::invalidInput});
        refresh();
    }
    NavigationSessionReport advance(std::uint64_t maximum) override {
        return advanceImpl(maximum, nullptr);
    }
    NavigationFrameReport advanceFrame(NavigationFrameLimits limits) override {
        if (busy_) {
            fault_ = true;
            return {};
        }
        navigation_detail::Frame frame(limits, work_, report_.search.episode > 1);
        const auto pending = [this] { return report_.phase == NavigationSessionPhase::planning; };
        auto result = frame.run(upstream_, pending, [&] { advanceImpl(1, &frame); });
        result.validationPending = pending() && report_.search.search.status == SearchStatus::found;
        return result;
    }
    NavigationSessionReport advanceImpl(std::uint64_t maximum, navigation_detail::Frame* frame) {
        if (busy_) {
            fault_ = true;
            return report_;
        }
        busy_ = true;
        Leave leave{busy_};
        if (report_.phase != NavigationSessionPhase::planning)
            return report_;
        try {
            health();
            refresh();
            require(report_.search.graph == revisions_.graph
                        && report_.search.search.revision == revisions_.request,
                    NavigationIssue::invalidInput);
            if (report_.search.search.status == SearchStatus::inProgress) {
                if (frame && frame->expired()) {
                    settle();
                    return report_;
                }
                report_.search = query_->advance(maximum);
                health();
            }
            require(report_.search.graph == revisions_.graph
                        && report_.search.search.revision == revisions_.request,
                    NavigationIssue::invalidInput);
            if (report_.search.search.status == SearchStatus::found) {
                if (!frame || frame->startValidation())
                    assemble();
            } else if (report_.search.search.status == SearchStatus::noPath) {
                report_.phase = NavigationSessionPhase::noPath;
                retireDeparture();
            } else if (report_.search.search.status != SearchStatus::inProgress)
                failed({NavigationIssue::search});
        } catch (Failure failure) {
            failed(failure.problem);
        } catch (const std::bad_alloc&) {
            failed({pathMemory_.exhausted() ? NavigationIssue::memoryLimit
                                            : NavigationIssue::allocationFailure});
        } catch (...) {
            failed({NavigationIssue::callbackFailure});
        }
        settle();
        return report_;
    }
    void assemble() {
        physical();
        const auto& settings = configuration_.values();
        const auto search = report_.search.search;
        static_cast<void>(navigation_detail::pathTransitions(search.pathSize, settings));
        require(search.pathSize <= path_.max_size(), NavigationIssue::path);
        path_.resize(search.pathSize);
        const auto copied = query_->copyPath(path_);
        physical();
        require(copied == SearchCopyStatus::copied, NavigationIssue::path);
        auto prepared = navigation_detail::preparePath(
            path_,
            navigation_detail::completePath(search),
            report_.initial,
            report_.terminal,
            *graph_,
            *current_,
            request_,
            revisions_.request,
            settings,
            *work_,
            upstream_,
            [this] { physical(); },
            departure_ && departure_->connector ? &*departure_->connector : nullptr);
        report_.sequence = prepared.statistics;
        report_.peakAssemblyBytes = std::max(report_.peakAssemblyBytes, prepared.peakScratchBytes);
        physical();
        if (prepared.problem.issue != NavigationIssue::none)
            throw Failure{prepared.problem};
        sequence_ = std::move(prepared.sequence);
        report_.stopConnectorCost = prepared.stopConnectorCost;
        report_.phase = NavigationSessionPhase::ready;
        clearPath();
    }
    NavigationSessionUpdate update(std::shared_ptr<MovementWorld> snapshot,
                                   const SearchChangeSet& changes,
                                   SourceRevision request,
                                   WorkBudget& work) override {
        return change(std::move(snapshot), &changes, report_.initial, request, work);
    }
    NavigationSessionUpdate update(std::shared_ptr<MovementWorld> snapshot,
                                   const SearchChangeSet& changes,
                                   SearchState initial,
                                   SourceRevision request,
                                   WorkBudget& work) override {
        return change(std::move(snapshot), &changes, initial, request, work);
    }
    NavigationSessionUpdate
    reanchor(SearchState initial, SourceRevision request, WorkBudget& work) override {
        return change(snapshot_, nullptr, initial, request, work);
    }
    NavigationSessionUpdate reanchorFromStop(const NavigationStoppedDeparture& departure,
                                             SourceRevision request,
                                             WorkBudget& work) override {
        const auto input = departure;
        return change(snapshot_, nullptr, input.anchor, request, work, &input);
    }
    NavigationSessionUpdate change(std::shared_ptr<MovementWorld> snapshot,
                                   const SearchChangeSet* changes,
                                   SearchState initial,
                                   SourceRevision request,
                                   WorkBudget& work,
                                   const NavigationStoppedDeparture* departure = nullptr) {
        using Status = IncrementalUpdateStatus;
        if (busy_) {
            fault_ = true;
            return {{Status::busy, SearchStatus::invalidSource, 0},
                    false,
                    {NavigationIssue::invalidInput}};
        }
        if (cancelled_ || fault_)
            return {{Status::terminal, SearchStatus::cancelled, 0}, false, {}};
        if (!owned(snapshot))
            return {{Status::invalidUpdate, SearchStatus::invalidSource, 0},
                    false,
                    {NavigationIssue::invalidSettings}};
        busy_ = true;
        Leave leave{busy_};
        const auto stopped = departure && execution_ ? execution_->stopped() : std::nullopt;
        if (departure && !stopped) {
            if (execution_
                && (execution_->pending()
                    || execution_->report().authority != ExecutionAuthority::notOwned))
                return {{Status::busy, SearchStatus::inProgress, 0}, false, {}};
            return {{Status::invalidUpdate, SearchStatus::invalidSource, 0},
                    false,
                    {NavigationIssue::invalidInput}};
        }
        const auto before = query_->report();
        if (cancelled_ || fault_) {
            settle();
            return {{Status::terminal,
                     cancelled_ ? SearchStatus::cancelled : SearchStatus::invalidSource,
                     0},
                    false,
                    report_.problem};
        }
        if (report_.phase == NavigationSessionPhase::planning
            || before.search.status == SearchStatus::inProgress)
            return {{Status::busy, SearchStatus::inProgress, 0}, false, {}};
        if (before.search.status != SearchStatus::found
            && before.search.status != SearchStatus::noPath)
            return {{Status::terminal, before.search.status, 0}, false, {NavigationIssue::search}};
        bool committed = false;
        const auto started = work.used();
        IncrementalSearchUpdate outcome{Status::refused, SearchStatus::invalidSource, 0};
        QuotaResource scratch(configuration_.values().incremental->maximumScratchBytes, upstream_);
        const auto settled = [&](IncrementalSearchUpdate result, NavigationProblem problem) {
            const auto used = work.used() - started;
            report_.peakUpdateBytes = std::max(report_.peakUpdateBytes, scratch.peak());
            settle();
            if (cancelled_)
                result = {Status::terminal, SearchStatus::cancelled, result.work};
            else if (fault_)
                result = {Status::terminal, SearchStatus::invalidSource, result.work};
            return NavigationSessionUpdate{
                result, committed, cancelled_ ? report_.problem : problem, used};
        };
        const auto staleDeparture = [&] {
            return settled({Status::invalidUpdate, SearchStatus::stale, 0},
                           {NavigationIssue::stale});
        };
        try {
            if (departure) {
                const auto& observation = departure->observation;
                if (!navigation_detail::confirmsStoppedDeparture(
                        *stopped, observation, departure->connector.has_value())
                    || current_->revision() != observation.source
                    || snapshot->revision() != observation.source)
                    return staleDeparture();
                require(work.consume(1), NavigationIssue::workLimit);
            }
            const auto revision = changes ? changes->to() : revisions_.graph;
            const auto& routing = configuration_.values().routePreference;
            if (routing && !supportsMovementRoute(*routing, *snapshot))
                return settled({Status::invalidUpdate, SearchStatus::unsupported, 0},
                               {NavigationIssue::unsupported});
            auto next =
                changes ? std::make_shared<MovementSearchGraph>(
                              source_, snapshot, configuration_.values().checks, revision, routing)
                        : graph_;
            const auto apply = [&] {
                const auto started = work.used();
                try {
                    const IncrementalSearchRequest search{initial, report_.terminal, request};
                    if (changes)
                        outcome = query_->update(next, *changes, search, work);
                    else if (departure && initial == report_.initial)
                        outcome = query_->refresh(search, work);
                    else
                        outcome = query_->reanchor(search, work);
                    return outcome;
                } catch (...) {
                    outcome.work = work.used() - started;
                    throw;
                }
            };
            if (source_->revision() != revisions_.source
                || graph_->revision() != revisions_.graph) {
                // A lost old snapshot is not a recoverable preflight refusal.
                // Let the solver latch its stale-view check; never resolve more
                // canonical data from this invalidated source.
                auto result = apply();
                failed({NavigationIssue::stale});
                result.status = Status::terminal;
                result.problem = SearchStatus::stale;
                return settled(result, report_.problem);
            }
            const auto staged = [&] {
                require(!fault_ && !cancelled_, NavigationIssue::invalidInput);
                require(!work.exhausted(), NavigationIssue::workLimit);
                require(!scratch.exhausted(), NavigationIssue::memoryLimit);
                require(!scratch.allocationFailed(), NavigationIssue::allocationFailure);
                require(source_->revision() == revisions_.source
                            && graph_->revision() == revisions_.graph
                            && next->revision() == revision,
                        NavigationIssue::stale);
            };
            staged();
            auto state = request_.initial;
            if (initial != report_.initial) {
                // O(1) retained metadata, no copied world/directory. The source's
                // resolution/callback/allocation costs are additional; all use
                // this episode grant and bounded incremental scratch. Resolve
                // before solver adoption, never infer a state from a nearby pose.
                require(work.consume(1), NavigationIssue::workLimit);
                WorkContext context{work, scratch};
                const auto found = source_->state(initial, context);
                staged();
                sourceStatus(found.status);
                require(found.state && found.state->position.finite()
                            && found.state->velocity.finite(),
                        NavigationIssue::invalidInput);
                state = *found.state;
            }
            std::optional<StoppedDeparture> nextDeparture;
            if (departure) {
                const auto& observation = departure->observation;
                // Source callbacks can advance the live world independently of
                // the graph. Each boundary compares one revision in O(1) time
                // and space, excluding the host's revision lookup.
                if (current_->revision() != observation.source)
                    return staleDeparture();
                nextDeparture.emplace(StoppedDeparture{observation, {}});
                if (state != observation.state) {
                    if (!departure->connector)
                        return settled({Status::requiresRestart, SearchStatus::unsupported, 0},
                                       {NavigationIssue::unsupported,
                                        SearchSourceStatus::ready,
                                        SearchCreationStatus::ready,
                                        MovementStatus::unsupported,
                                        MovementRefusal::endpoint});
                    WorkContext context{work, scratch};
                    const auto found = next->describe(*departure->connector, context);
                    staged();
                    sourceStatus(found.status);
                    if (current_->revision() != observation.source)
                        return staleDeparture();
                    require(found.transition && owned(found.transition->model)
                                && (found.transition->from == initial
                                    || found.transition->target == initial),
                            NavigationIssue::invalidInput);
                    const auto& link = *found.transition;
                    const auto& canonical =
                        link.from == initial ? link.request.initial : link.request.terminal;
                    require(canonical == state && link.request.body.value == request_.body.value,
                            NavigationIssue::invalidInput);
                    const MovementRequest connection{
                        observation.state, state, request_.body, link.request.duration};
                    const auto prepared = prepareMovement(*link.model,
                                                          connection,
                                                          *current_,
                                                          configuration_.values().checks,
                                                          work,
                                                          scratch);
                    staged();
                    if (current_->revision() != observation.source)
                        return staleDeparture();
                    if (prepared.status != MovementStatus::ready)
                        throw Failure{
                            navigation_detail::movementProblem(prepared.status, prepared.refusal)};
                    require(bool(prepared.candidate), NavigationIssue::invalidInput);
                    nextDeparture->connector.emplace(PreparedMovementPhase{
                        link.model, *prepared.candidate, 0, connection.duration});
                } else
                    require(!departure->connector, NavigationIssue::invalidInput);
            }
            // One fixed-size control only for an explicitly stopped departure.
            // O(1) retained storage, separate from the canonical solver/PMR
            // payload. Allocate before adoption so allocation failure cannot
            // consume an episode or its prepared path.
            auto stagedDeparture =
                nextDeparture ? std::make_unique<StoppedDeparture>(std::move(*nextDeparture))
                              : nullptr;
            auto result = apply();
            const auto after = query_->report();
            committed = after.episode > before.episode && after.graph == revision
                        && after.search.revision == request;
            if (committed) {
                // Commit metadata BEFORE retiring old owners: their destructors
                // may call back. Episode/request detect SAME-graph adoption too.
                // At most old+new views; no version ancestry or new controller.
                auto oldGraph = std::move(graph_);
                auto oldSnapshot = std::move(snapshot_);
                graph_ = std::move(next);
                snapshot_ = std::move(snapshot);
                revisions_.graph = revision;
                revisions_.request = request;
                work_ = &work;
                report_.initial = initial;
                request_.initial = state;
                report_.phase = NavigationSessionPhase::planning;
                report_.problem = {};
                report_.sequence = {};
                report_.smoothing.reset();
                report_.stopConnectorCost.reset();
                departure_ = std::move(stagedDeparture);
                report_.controlBytes =
                    sizeof(Session) + (departure_ ? sizeof(StoppedDeparture) : 0);
                sequence_.reset();
                clearPath();
                oldGraph.reset();
                oldSnapshot.reset();
                health();
            }
            if (result.accepted() && !committed) {
                fault_ = true;
                failed({NavigationIssue::invalidInput});
            } else if (result.status == Status::terminal)
                failed({NavigationIssue::search});
            return settled(result, report_.problem);
        } catch (Failure failure) {
            const bool terminal = committed || cancelled_ || fault_
                                  || failure.problem.issue == NavigationIssue::stale;
            if (terminal)
                failed(failure.problem);
            const auto problem =
                cancelled_                                              ? SearchStatus::cancelled
                : failure.problem.issue == NavigationIssue::stale       ? SearchStatus::stale
                : failure.problem.issue == NavigationIssue::workLimit   ? SearchStatus::workLimit
                : failure.problem.issue == NavigationIssue::memoryLimit ? SearchStatus::memoryLimit
                : failure.problem.issue == NavigationIssue::allocationFailure
                    ? SearchStatus::allocationFailure
                : departure
                        && (failure.problem.source == SearchSourceStatus::missingData
                            || failure.problem.movement == MovementStatus::missingData)
                    ? SearchStatus::missingData
                    : SearchStatus::invalidSource;
            return settled({terminal ? Status::terminal : Status::refused, problem, outcome.work},
                           failure.problem);
        } catch (const std::bad_alloc&) {
            const auto memory = scratch.exhausted();
            NavigationProblem p{memory ? NavigationIssue::memoryLimit
                                       : NavigationIssue::allocationFailure};
            if (committed)
                failed(p);
            return settled({committed ? Status::terminal : Status::refused,
                            memory ? SearchStatus::memoryLimit : SearchStatus::allocationFailure,
                            outcome.work},
                           p);
        } catch (...) {
            NavigationProblem p{NavigationIssue::callbackFailure};
            if (committed)
                failed(p);
            return settled({committed ? Status::terminal : Status::refused,
                            SearchStatus::callbackFailure,
                            outcome.work},
                           p);
        }
    }
    void cancel() noexcept override {
        cancelled_ = true;
        if (busy_)
            return;
        busy_ = true;
        Leave leave{busy_};
        settle();
    }
    SearchCopyStatus copyPath(std::span<SearchPathStep> output) noexcept override {
        if (busy_) {
            fault_ = true;
            return SearchCopyStatus::notReady;
        }
        if (report_.phase != NavigationSessionPhase::ready || !query_)
            return SearchCopyStatus::notReady;
        busy_ = true;
        Leave leave{busy_};
        try {
            physical();
            const auto copied = query_->copyPath(output);
            if (copied == SearchCopyStatus::workLimit || copied == SearchCopyStatus::stale)
                failed({NavigationIssue::search});
            settle();
            return copied;
        } catch (Failure failure) {
            failed(failure.problem);
            settle();
            return failure.problem.issue == NavigationIssue::stale ? SearchCopyStatus::stale
                                                                   : SearchCopyStatus::notReady;
        } catch (...) {
            failed({NavigationIssue::callbackFailure});
            settle();
            return SearchCopyStatus::notReady;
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
        if (report_.phase != NavigationSessionPhase::ready || !sequence_) {
            navigation_detail::smoothingFailure(result, {NavigationIssue::invalidInput});
            return result;
        }
        busy_ = true;
        Leave leave{busy_};
        bool stale = false;
        if (groundSurface_)
            permissions.ground = groundSurface_;
        result = navigation_detail::smoothPrepared(
            sequence_,
            report_.sequence,
            report_.smoothing,
            configuration_,
            *current_,
            registry,
            permissions,
            revision,
            work,
            upstream_,
            [&] {
                require(!cancelled_ && !fault_, NavigationIssue::invalidInput);
                stale = source_->revision() != revisions_.source
                        || graph_->revision() != revisions_.graph
                        || snapshot_->revision() != current_->revision();
                require(!stale, NavigationIssue::stale);
                require(!work.exhausted(), NavigationIssue::workLimit);
            });
        if (stale || (result.committed && result.problem.issue != NavigationIssue::none))
            failed(result.problem);
        else if (result.committed && result.report.changed)
            report_.stopConnectorCost.reset();
        // No execution_, pending command or receipt is touched by preparation.
        settle();
        return result;
    }
    NavigationAdmission admit(SourceRevision identity, WorkBudget& work) override {
        if (busy_) {
            fault_ = true;
            return {NavigationAdmissionStatus::refused, {NavigationIssue::invalidInput}};
        }
        busy_ = true;
        Leave leave{busy_};
        if (execution_) {
            const auto r = execution_->report();
            if (execution_->pending() || r.authority != ExecutionAuthority::notOwned
                || !terminal(r.phase))
                return {NavigationAdmissionStatus::authorityUnresolved, {}};
        }
        if (report_.phase != NavigationSessionPhase::ready || !sequence_)
            return {NavigationAdmissionStatus::notReady, {}};
        if (navigation_detail::requiresFollowingPolicy(configuration_.values()))
            return {NavigationAdmissionStatus::refused, {NavigationIssue::invalidSettings}};
        if (lastExecution_ == identity
            || (departure_ && departure_->previousExecution
                && (!identity.identity || !identity.revision
                    || identity.identity == departure_->previousExecution->identity)))
            return {NavigationAdmissionStatus::refused, {NavigationIssue::invalidInput}};
        try {
            physical();
            if (execution_) {
                execution_.reset();
                physical();
            }
            const auto& settings = configuration_.values();
            execution_.emplace(std::move(sequence_),
                               *current_,
                               nullptr,
                               settings.execution,
                               settings.checks,
                               identity,
                               work,
                               upstream_,
                               std::shared_ptr<const MovementPhasePolicy>{},
                               std::nullopt,
                               departure_ ? std::optional{departure_->observation} : std::nullopt);
            retireDeparture();
            lastExecution_ = identity;
            if (cancelled_ || fault_) {
                execution_->requestInterruption();
                settle();
                return {
                    NavigationAdmissionStatus::refused, {NavigationIssue::invalidInput}, {}, true};
            }
            return {NavigationAdmissionStatus::ready, {}, {}, true};
        } catch (Failure failure) {
            failed(failure.problem);
            settle();
            return {NavigationAdmissionStatus::refused, failure.problem};
        }
    }
    NavigationAdmission
    follow(SourceRevision identity, NavigationFollowingInput input, WorkBudget& work) override {
        NavigationAdmission result{NavigationAdmissionStatus::refused, {}};
        if (busy_) {
            fault_ = true;
            result.problem.issue = NavigationIssue::invalidInput;
            return result;
        }
        if (execution_) {
            const auto r = execution_->report();
            if (execution_->pending() || r.authority != ExecutionAuthority::notOwned
                || !terminal(r.phase)) {
                result.status = NavigationAdmissionStatus::authorityUnresolved;
                return result;
            }
        }
        if (report_.phase != NavigationSessionPhase::ready || !sequence_) {
            result.status = NavigationAdmissionStatus::notReady;
            return result;
        }
        if (lastExecution_ == identity
            || (departure_ && departure_->previousExecution
                && (!identity.identity || !identity.revision
                    || identity.identity == departure_->previousExecution->identity))) {
            result.problem.issue = NavigationIssue::invalidInput;
            return result;
        }
        busy_ = true;
        Leave leave{busy_};
        bool stale = false;
        const auto guard = [&] {
            stale = source_->revision() != revisions_.source
                    || graph_->revision() != revisions_.graph
                    || snapshot_->revision() != current_->revision();
            require(!stale, NavigationIssue::stale);
            physical();
            require(!work.exhausted(), NavigationIssue::workLimit);
        };
        {
            try {
                guard();
                auto prepared = navigation_detail::prepareFollowing(
                    configuration_, *sequence_, input, *current_, work, upstream_);
                result.following =
                    navigation_detail::followingReport(configuration_, *sequence_, input, prepared);
                guard();
                result.problem =
                    navigation_detail::movementProblem(prepared.status, MovementRefusal::none);
                if (prepared.status == MovementStatus::ready) {
                    require(bool(prepared.policy), NavigationIssue::invalidInput);
                    // Terminal old control is explicitly retired BEFORE new
                    // publication. Its PMR/model destructors may cancel/reenter.
                    // At most old+new data, no copied geometry or authority gap
                    // while moving: the old physical authority is already gone.
                    execution_.reset();
                    guard();
                    const auto& settings = configuration_.values();
                    execution_.emplace(std::move(sequence_),
                                       *current_,
                                       nullptr,
                                       settings.execution,
                                       settings.checks,
                                       identity,
                                       work,
                                       upstream_,
                                       std::move(prepared.policy),
                                       std::nullopt,
                                       departure_ ? std::optional{departure_->observation}
                                                  : std::nullopt);
                    retireDeparture();
                    lastExecution_ = identity;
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
        if (stale)
            failed({NavigationIssue::stale});
        if ((cancelled_ || fault_ || stale) && result.committed)
            execution_->requestInterruption();
        settle();
        if (cancelled_ || fault_ || stale)
            result.status = NavigationAdmissionStatus::refused;
        return result;
    }
    std::optional<ExecutionReport> execution() const noexcept override {
        return execution_ ? std::optional{execution_->report()} : std::nullopt;
    }
    const MovementExecution* currentAuthority() const noexcept override {
        return !busy_ && execution_ ? &*execution_ : nullptr;
    }
    std::optional<MovementObservation> arrival() const noexcept override {
        return execution_ ? execution_->arrival() : std::nullopt;
    }
    std::optional<NavigationStop> stopped() const noexcept override {
        return !busy_ && execution_ ? NavigationStop::capture(*execution_) : std::nullopt;
    }
    std::optional<MovementEngagement> engagement() const noexcept override {
        return !busy_ && execution_ ? execution_->engagement() : std::nullopt;
    }
    std::optional<ExecutionProposal> propose(const MovementObservation& observation,
                                             double step,
                                             const AvoidancePhaseInput* avoidance) override {
        if (busy_) {
            fault_ = true;
            return {};
        }
        if (!execution_)
            return {};
        busy_ = true;
        Leave leave{busy_};
        auto result = execution_->propose(observation, step, avoidance);
        settle();
        return result;
    }
    std::optional<ExecutionUpdate> acknowledge(const ExecutionReceipt& receipt) override {
        if (busy_) {
            fault_ = true;
            return {};
        }
        if (!execution_)
            return {};
        busy_ = true;
        Leave leave{busy_};
        auto result = execution_->acknowledge(receipt);
        settle();
        return result;
    }
    std::optional<ExecutionUpdate> requestInterruption() noexcept override {
        if (busy_) {
            fault_ = true;
            return {};
        }
        if (!execution_)
            return {};
        busy_ = true;
        Leave leave{busy_};
        return execution_->requestInterruption();
    }
    const MovementCommand* pending() const noexcept override {
        return execution_ && execution_->pending() ? &*execution_->pending() : nullptr;
    }
    NavigationConfiguration configuration_;
    std::shared_ptr<MovementWorld> current_;
    std::shared_ptr<MovementSource> source_;
    std::optional<GroundCorridorSurface> groundSurface_;
    std::span<const SearchState> sourcePorts_;
    std::shared_ptr<const std::pmr::vector<MovementSourceLink>> smoothingTransfers_;
    std::shared_ptr<MovementWorld> snapshot_;
    MovementSequenceRequest request_;
    NavigationSessionRevisions revisions_;
    WorkBudget* work_;
    std::pmr::memory_resource& upstream_;
    QuotaResource pathMemory_;
    std::pmr::vector<SearchPathStep> path_;
    std::shared_ptr<MovementSearchGraph> graph_;
    std::unique_ptr<IncrementalSearchSession> query_;
    std::unique_ptr<MovementSequence> sequence_;
    std::optional<MovementExecution> execution_;
    std::unique_ptr<StoppedDeparture> departure_;
    std::optional<SourceRevision> lastExecution_;
    NavigationSessionReport report_{};
    bool busy_{}, fault_{}, cancelled_{};
};
} // namespace
NavigationSessionBuild NavigationBuilder::buildSession(MovementState initial,
                                                       MovementState terminal,
                                                       NavigationSessionRevisions revisions,
                                                       WorkBudget& work,
                                                       std::pmr::memory_resource& upstream) const {
    return buildSessionImpl(initial, terminal, revisions, work, upstream, nullptr);
}
NavigationSessionBuild
NavigationBuilder::buildSessionImpl(MovementState initial,
                                    MovementState terminal,
                                    NavigationSessionRevisions revisions,
                                    WorkBudget& work,
                                    std::pmr::memory_resource& upstream,
                                    const StoppedDeparture* departure) const {
    if (busy_) {
        fault_ = true;
        return {{NavigationIssue::invalidInput}, {}};
    }
    busy_ = true;
    Leave leave{busy_};
    std::optional<QuotaResource> scratch;
    try {
        require(!fault_, NavigationIssue::invalidInput);
        require(body_ && configuration_ && incremental_ && owned(worldOwner_) && owned(snapshot_)
                    && (ground_ || volume_ || composition_ || source_),
                NavigationIssue::invalidSettings);
        require(configuration_->values().incremental.has_value(), NavigationIssue::invalidSettings);
        require(!source_
                    || configuration_->values().routingDomains
                           == NavigationRoutingDomains::groundAndVolume,
                NavigationIssue::unsupported);
        const bool resolved = configuration_->hasMovements();
        require(!resolved || !movementsSelected_, NavigationIssue::invalidSettings);
        require(!source_ || !movementsSelected_, NavigationIssue::invalidSettings);
        require(!source_ || !resolved, NavigationIssue::unsupported);
        require((!ground_ || (owned(meshOwner_) && owned(samplerOwner_)))
                    && (!volume_ || owned(volumeOwner_)) && (!source_ || owned(sourceOwner_)),
                NavigationIssue::invalidSettings);
        require(initial.position.finite() && initial.velocity.finite() && terminal.position.finite()
                    && terminal.velocity.finite(),
                NavigationIssue::invalidInput);
        require(!work.exhausted(), NavigationIssue::workLimit);
        if (const auto& route = configuration_->values().routePreference)
            require(supportsMovementRoute(*route, *snapshot_), NavigationIssue::unsupported);
        navigation_detail::requireFollowingWorld(
            configuration_->values(), *worldOwner_, snapshot_.get());
        auto session = std::make_unique<Session>(*configuration_,
                                                 worldOwner_,
                                                 MovementSequenceRequest{initial, terminal, *body_},
                                                 revisions,
                                                 work,
                                                 upstream);
        session->snapshot_ = snapshot_;

        SearchState start, goal;
        const auto& settings = session->configuration_.values();
        if (ground_)
            session->groundSurface_ =
                GroundCorridorSurface{ground_->mesh, ground_->settings.maximumProjectionDistance};
        else if (composition_ && composition_->ground
                 && (!composition_->volume
                     || settings.routingDomains == NavigationRoutingDomains::ground)) {
            const auto& ground = *composition_->ground;
            session->groundSurface_ =
                GroundCorridorSurface{ground.mesh.get(), ground.settings.maximumProjectionDistance};
        }
        if (ground_ || volume_ || composition_) {
            auto prepared = prepareSource(initial, terminal, revisions.source, work, upstream);
            session->report_.sourceResidentBytes = prepared.residentBytes;
            session->report_.sourcePeakBytes = prepared.peakBytes;
            session->report_.sourceControlBytes = prepared.controlBytes;
            session->report_.sourceComposition = prepared.composition;
            session->report_.canonicalStateCount = prepared.canonicalStateCount;
            session->source_ = std::move(prepared.source);
            session->sourcePorts_ = prepared.ports;
            session->smoothingTransfers_ = std::move(prepared.transfers);
            start = prepared.initial;
            goal = prepared.terminal;
            initial = prepared.initialState;
            terminal = prepared.terminalState;
            session->request_ = {initial, terminal, *body_};
        } else {
            session->source_ = sourceOwner_;
            start = source_->initial;
            goal = source_->terminal;
        }
        require(session->source_->revision() == revisions.source, NavigationIssue::stale);
        session->report_.initial = start;
        session->report_.terminal = goal;
        session->graph_ = std::make_shared<MovementSearchGraph>(session->source_,
                                                                session->snapshot_,
                                                                settings.checks,
                                                                revisions.graph,
                                                                settings.routePreference);
        scratch.emplace(settings.sequence.maximumScratchBytes, upstream);
        WorkContext context{work, *scratch};
        const auto healthy = [&] {
            session->health();
            require(!scratch->exhausted(), NavigationIssue::memoryLimit);
            require(!scratch->allocationFailed(), NavigationIssue::allocationFailure);
            if (departure)
                require(world_->revision() == departure->observation.source
                            && snapshot_->revision() == departure->observation.source,
                        NavigationIssue::stale);
            require(!fault_, NavigationIssue::invalidInput);
        };
        const auto from = session->source_->state(start, context);
        healthy();
        sourceStatus(from.status);
        const auto to = session->source_->state(goal, context);
        healthy();
        sourceStatus(to.status);
        require(from.state && to.state && *from.state == initial && *to.state == terminal,
                NavigationIssue::invalidInput);
        if (departure) {
            require(departure->observation.source == world_->revision()
                        && departure->observation.source == snapshot_->revision(),
                    NavigationIssue::stale);
            Session::StoppedDeparture stopped{
                departure->observation, {}, departure->previousExecution};
            if (departure->connectorModel) {
                // One optional prefix uses the existing physical preparer and
                // scratch/grant. O(1) retained metadata, excluding model/world
                // callbacks and their bounded preparation work/temporary memory.
                const auto prepared = prepareMovement(
                    *departure->connectorModel,
                    {departure->observation.state, initial, *body_, departure->connectorDuration},
                    *world_,
                    settings.checks,
                    work,
                    *scratch);
                healthy();
                require(world_->revision() == departure->observation.source,
                        NavigationIssue::stale);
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
            session->departure_ = std::make_unique<Session::StoppedDeparture>(std::move(stopped));
            session->report_.controlBytes += sizeof(Session::StoppedDeparture);
        }
        const auto resources = *settings.incremental;
        auto created = incremental_->create(settings.strategy,
                                            session->graph_,
                                            {start, goal, revisions.request},
                                            {settings.search.maximumStates,
                                             settings.search.maximumQueuedEntries,
                                             settings.search.maximumBytes,
                                             resources.maximumScratchBytes,
                                             resources.maximumChangedStates},
                                            work,
                                            upstream);
        healthy();
        if (created.status != IncrementalCreationStatus::ready)
            return {{NavigationIssue::strategy}, {}, created.status};
        require(bool(created.session), NavigationIssue::invalidInput);
        session->query_ = std::move(created.session);
        session->refresh();
        require(session->report_.search.graph == revisions.graph
                    && session->report_.search.search.revision == revisions.request,
                NavigationIssue::invalidInput);
        return {{}, std::move(session)};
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
