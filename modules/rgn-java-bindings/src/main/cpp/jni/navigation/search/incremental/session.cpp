// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "incremental_values.h"
#include "incremental_methods.h"
#include <cmath>
#include <limits>
#include <vector>

namespace rgn_java::jni::navigation::incremental {
using factory::operationStatus;
using factory::queryStatus;
Definition::Definition(JNIEnv& env, jobject callback, Capabilities input)
    : dispatch(env, callback, values::callbackClass, 64),
      methods(std::make_unique<values::MethodIds>(env, dispatch)), capabilities(input) {
    auto type = checked(env, env.FindClass("rgn/navigation/search/IncrementalAlgorithm"));
    requireInstance(env, callback, type);
    env.DeleteLocalRef(type);
}
Definition::~Definition() = default;
std::size_t Definition::controlBytes() noexcept {
    return sizeof(Definition) + sizeof(values::MethodIds);
}
AlgorithmSnapshot snapshot(const rgn::IncrementalSearchReport& value) noexcept {
    return {factory::snapshot(value.search), 0, 0, 0};
}
Session::Session(std::shared_ptr<factory::RegistryState> root,
                 std::shared_ptr<Definition> definition,
                 std::shared_ptr<const rgn::RevisableSearchGraph> graph,
                 rgn::IncrementalSearchRequest request,
                 rgn::IncrementalSearchLimits limits,
                 rgn::WorkBudget& work,
                 std::pmr::memory_resource& upstream)
    : root_(std::move(root)), definition_(std::move(definition)), graph_(std::move(graph)),
      request_(request), limits_(limits), grant_(&work), upstream_(upstream),
      memory_(limits.maximumRetainedBytes, upstream), workspace_(&memory_),
      localLedger_{root_->delegation},
      ledger_(Creating::current ? Creating::current->ledger : localLedger_),
      depth_(Creating::current ? Creating::current->depth : 0), children_(&memory_) {
    result_.search.revision = request_.revision;
    result_.graph = graph_ ? graph_->revision() : rgn::SourceRevision{};
    result_.episode = 1;
    if (!result_.graph.identity || !result_.graph.revision || !request_.revision.identity
        || !request_.revision.revision) {
        fail(rgn::SearchStatus::invalidSource);
        return;
    }
    if (root_->liveQueries == std::numeric_limits<std::size_t>::max()) {
        fail(rgn::SearchStatus::numericRange);
        return;
    }
    ++root_->liveQueries;
    retained_ = true;
    try {
        Scope scope(*this, graph_, request_, work, work.limit() - work.used(), {}, nullptr, true);
        if (!work.consume(1) || !scope.visit(sizeof(AlgorithmInput) + sizeof(AlgorithmSnapshot))) {
            account(scope, true);
            healthy(scope);
            return;
        }
        auto value = definition_->dispatch.call(
            snapshot(result_), [&](JNIEnv& env, jclass type, jobject algorithm) {
                auto input =
                    values::copyValue(env, AlgorithmInput{result_.graph, request_, limits_});
                auto created = checked(env,
                                       env.CallStaticObjectMethod(type,
                                                                  definition_->methods->create,
                                                                  algorithm,
                                                                  input,
                                                                  static_cast<jlong>(scope.token()),
                                                                  root_->life.get()));
                try {
                    GlobalReference lease(env, created);
                    auto initial = checked(
                        env,
                        env.CallStaticObjectMethod(type, definition_->methods->initial, created));
                    auto result = values::readValue<AlgorithmSnapshot>(env, initial);
                    lease_.emplace(std::move(lease));
                    return result;
                } catch (...) {
                    root_->retire(created, factory::RegistryState::Retirement::repair);
                    throw;
                }
            });
        accept(value, scope);
        account(scope, true);
        healthy(scope);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        fail(rgn::SearchStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        fail(rgn::SearchStatus::allocationFailure);
    } catch (const std::overflow_error&) {
        fail(rgn::SearchStatus::numericRange);
    } catch (...) {
        fail(rgn::SearchStatus::callbackFailure);
    }
}
Session::~Session() {
    if (lease_) {
        root_->retire(lease_->get(), factory::RegistryState::Retirement::repair);
        lease_.reset();
    }
    children_.clear();
    if (retained_)
        --root_->liveQueries;
}
rgn::IncrementalSearchReport Session::report() const noexcept {
    auto value = result_;
    value.search.statistics.residentBytes = memory_.resident();
    value.search.statistics.peakBytes = memory_.peak();
    value.search.statistics.controlBytes = sizeof(Session) + childControl_;
    return value;
}
void Session::fail(rgn::SearchStatus code) noexcept {
    result_.search.status = code;
    result_.search.pathSize = 0;
}
bool Session::accept(const AlgorithmSnapshot& input, Scope& scope) noexcept {
    const auto& value = input.search;
    if (input.ownSteps < ownSteps_ || input.ownExpansions < ownExpansions_
        || input.ownSteps - ownSteps_ > *scope.steps
        || input.ownSteps - ownSteps_ > scope.grant.used() - scope.beforeWork
        || input.ownExpansions - ownExpansions_ > input.ownSteps - ownSteps_
        || input.ownPendingChangedStates > pendingLimit_ || value.revision != request_.revision
        || !std::isfinite(value.cost) || value.cost < 0 || value.states > limits_.maximumStates
        || value.queued > limits_.maximumQueuedEntries || value.states < childStates_
        || value.queued < childQueued_
        || value.staleEntries < result_.search.statistics.staleEntries
        || value.staleEntries > scope.grant.used()
        || (value.phase == rgn::SearchStatus::found
            && (!value.pathSize || value.pathSize > limits_.maximumStates))
        || (value.phase != rgn::SearchStatus::found && value.pathSize)) {
        fail(rgn::SearchStatus::invalidSource);
        return false;
    }
    *scope.steps -= input.ownSteps - ownSteps_;
    scope.expansions += input.ownExpansions - ownExpansions_;
    ownSteps_ = input.ownSteps;
    ownExpansions_ = input.ownExpansions;
    ownPending_ = input.ownPendingChangedStates;
    if (ownPending_ > std::numeric_limits<std::size_t>::max() - childPending_) {
        fail(rgn::SearchStatus::numericRange);
        return false;
    }
    result_.pendingChangedStates = ownPending_ + childPending_;
    result_.search.status = value.phase;
    result_.search.pathSize = value.pathSize;
    result_.search.cost = value.cost;
    result_.search.statistics.states = value.states;
    result_.search.statistics.queued = value.queued;
    result_.search.statistics.staleEntries = value.staleEntries;
    return true;
}
void Session::account(Scope& scope, bool episode) noexcept {
    const auto used = scope.grant.used() - scope.beforeWork;
    const auto maximum = static_cast<std::uint64_t>(std::numeric_limits<jlong>::max());
    if (used > maximum - result_.totalWork) {
        fail(rgn::SearchStatus::numericRange);
        return;
    }
    result_.totalWork += used;
    result_.peakScratchBytes = std::max(result_.peakScratchBytes, scope.scratch.peak());
    if (episode) {
        auto& stats = result_.search.statistics;
        if (used > maximum - stats.work || scope.sourceCalls > maximum - stats.sourceCalls
            || scope.expansions > maximum - stats.expansions
            || scope.generated > maximum - stats.generated) {
            fail(rgn::SearchStatus::numericRange);
            return;
        }
        stats.work += used;
        stats.sourceCalls += scope.sourceCalls;
        stats.expansions += scope.expansions;
        stats.generated += scope.generated;
    }
}
bool Session::healthy(Scope& scope) {
    if (auto* call = Call::current(); call && call->failed())
        fail(rgn::SearchStatus::callbackFailure);
    else if (scope.status() != rgn::SearchSourceStatus::ready)
        fail(queryStatus(scope.status()));
    else if (memory_.exhausted())
        fail(rgn::SearchStatus::memoryLimit);
    else if (memory_.allocationFailed())
        fail(rgn::SearchStatus::allocationFailure);
    else if (scope.graph->revision() != result_.graph)
        fail(rgn::SearchStatus::stale);
    if (result_.search.status == rgn::SearchStatus::noPath) {
        const auto complete = scope.graph->exhaustionStatus();
        if (complete != rgn::SearchSourceStatus::ready)
            fail(queryStatus(complete));
    }
    return result_.search.status == rgn::SearchStatus::inProgress
           || result_.search.status == rgn::SearchStatus::found
           || result_.search.status == rgn::SearchStatus::noPath;
}
rgn::IncrementalSearchReport Session::advance(std::uint64_t maximum) {
    if (result_.search.status != rgn::SearchStatus::inProgress || !maximum)
        return report();
    try {
        Scope scope(*this, graph_, request_, *grant_, maximum);
        if (healthy(scope) && grant_->consume(1) && scope.visit(sizeof(AlgorithmSnapshot))) {
            auto value = definition_->dispatch.call(
                snapshot(result_), [&](JNIEnv& env, jclass type, jobject) {
                    return values::readValue<AlgorithmSnapshot>(
                        env,
                        checked(env,
                                env.CallStaticObjectMethod(type,
                                                           definition_->methods->advance,
                                                           lease_->get(),
                                                           static_cast<jlong>(scope.token()),
                                                           static_cast<jlong>(maximum))));
                });
            accept(value, scope);
        }
        account(scope, true);
        healthy(scope);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        fail(rgn::SearchStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        fail(rgn::SearchStatus::allocationFailure);
    } catch (const std::overflow_error&) {
        fail(rgn::SearchStatus::numericRange);
    } catch (...) {
        fail(rgn::SearchStatus::callbackFailure);
    }
    return report();
}
rgn::IncrementalSearchUpdate Session::update(std::shared_ptr<const rgn::RevisableSearchGraph> graph,
                                             const rgn::SearchChangeSet& changes,
                                             rgn::IncrementalSearchRequest request,
                                             rgn::WorkBudget& work) {
    return mutate(std::move(graph), &changes, request, work, Operation::update);
}
rgn::IncrementalSearchUpdate Session::reanchor(rgn::IncrementalSearchRequest request,
                                               rgn::WorkBudget& work) {
    return mutate(graph_, nullptr, request, work, Operation::reanchor);
}
rgn::IncrementalSearchUpdate Session::refresh(rgn::IncrementalSearchRequest request,
                                              rgn::WorkBudget& work) {
    return mutate(graph_, nullptr, request, work, Operation::refresh);
}
rgn::IncrementalSearchUpdate Session::mutate(std::shared_ptr<const rgn::RevisableSearchGraph> graph,
                                             const rgn::SearchChangeSet* changes,
                                             rgn::IncrementalSearchRequest request,
                                             rgn::WorkBudget& work,
                                             Operation operation) {
    using Update = rgn::IncrementalUpdateStatus;
    using Phase = rgn::SearchStatus;
    if (result_.search.status == Phase::inProgress)
        return {Update::busy, Phase::inProgress, 0};
    if (result_.search.status != Phase::found && result_.search.status != Phase::noPath)
        return {Update::terminal, result_.search.status, 0};
    if (graph_->revision() != result_.graph) {
        fail(Phase::stale);
        return {Update::terminal, Phase::stale, 0};
    }
    if (!graph)
        return {Update::invalidUpdate, Phase::invalidSource, 0};
    auto revision = graph->revision();
    const auto caps = definition_->capabilities;
    if (revision.identity != result_.graph.identity || request.terminal != request_.terminal
        || request.revision.identity != request_.revision.identity
        || (request.initial != request_.initial && !caps.movingStart)
        || (operation == Operation::reanchor && !caps.movingStart)
        || (operation == Operation::refresh && !caps.refresh))
        return {Update::requiresRestart, Phase::unsupported, 0};
    if (request.revision.revision <= request_.revision.revision
        || (changes ? changes->from() != result_.graph || changes->to() != revision
                          || revision.revision <= result_.graph.revision
                    : revision != result_.graph)
        || (operation == Operation::reanchor && request.initial == request_.initial)
        || (operation == Operation::refresh && request.initial != request_.initial))
        return {Update::invalidUpdate, Phase::invalidSource, 0};
    if (changes && changes->states().size() > limits_.maximumChangedStates)
        return {Update::refused, Phase::stateLimit, 0};
    if (result_.episode == static_cast<std::uint64_t>(std::numeric_limits<jlong>::max()))
        return {Update::refused, Phase::numericRange, 0};
    bool entered = false;
    Phase failure = Phase::inProgress;
    const auto beforeWork = work.used(), oldEpisode = result_.episode, oldTotal = result_.totalWork;
    const auto failed = [&](Phase code) {
        const auto used = work.used() - beforeWork;
        if (entered) {
            children_.clear();
            reservedStates_ = reservedQueued_ = childStates_ = childQueued_ = childControl_ =
                childPending_ = 0;
            graph_ = graph;
            request_ = request;
            grant_ = &work;
            const auto peak = result_.peakScratchBytes;
            result_ = {};
            result_.episode = oldEpisode + 1;
            result_.graph = revision;
            result_.search.revision = request.revision;
            result_.peakScratchBytes = peak;
            ownSteps_ = ownExpansions_ = ownPending_ = pendingLimit_ = 0;
            fail(code);
        }
        const auto maximum = static_cast<std::uint64_t>(std::numeric_limits<jlong>::max());
        if (used <= maximum - oldTotal)
            result_.totalWork = oldTotal + used;
        else {
            code = Phase::numericRange;
            if (entered)
                fail(code);
        }
        return rgn::IncrementalSearchUpdate{
            entered ? Update::accepted : Update::refused, code, used};
    };
    AlgorithmMutation output{
        Update::refused, Phase::invalidSource, {factory::snapshot(result_.search), 0, 0, 0}};
    try {
        Scope scope(*this, graph, request, work, 0, operation, changes);
        if (!work.consume(1))
            failure = Phase::workLimit;
        else {
            auto initial = presence(scope, request.initial),
                 terminal = presence(scope, request.terminal);
            if (scope.status() != rgn::SearchSourceStatus::ready)
                failure = queryStatus(scope.status());
            else if (!initial.present || !terminal.present)
                failure = Phase::invalidSource;
            else if (scope.visit(sizeof(AlgorithmChange) + sizeof(AlgorithmMutation))) {
                entered = true;
                output = definition_->dispatch.call(output, [&](JNIEnv& env, jclass type, jobject) {
                    auto change = values::copyValue(
                        env,
                        AlgorithmChange{
                            operation, revision, request, changes ? changes->states().size() : 0});
                    return values::readValue<AlgorithmMutation>(
                        env,
                        checked(env,
                                env.CallStaticObjectMethod(type,
                                                           definition_->methods->mutate,
                                                           lease_->get(),
                                                           static_cast<jlong>(scope.token()),
                                                           change)));
                });
            }
        }
        if (scope.status() != rgn::SearchSourceStatus::ready)
            failure = queryStatus(scope.status());
        if (auto* call = Call::current(); call && call->failed())
            failure = Phase::callbackFailure;
        if (entered && failure != Phase::inProgress)
            scope.irreversible = true;
        bool accepted = output.disposition == Update::accepted;
        if (scope.irreversible && !accepted) {
            accepted = true;
            if (failure == Phase::inProgress)
                failure = Phase::callbackFailure;
        }
        if (accepted) {
            // Q descendants: O(Q) metadata retirement, no graph/path copy. Old
            // and candidate grants remain alive until all stale borrows retire.
            for (const auto& child : children_)
                if (child.episode != scope.episode || child.uncertain)
                    failure = Phase::callbackFailure;
            prune(scope.episode, true);
            graph_ = scope.graph;
            request_ = request;
            grant_ = &work;
            const auto total = result_.totalWork, episode = result_.episode;
            const auto peak = result_.peakScratchBytes;
            result_ = {};
            result_.totalWork = total;
            result_.episode = episode + 1;
            result_.peakScratchBytes = peak;
            result_.graph = revision;
            result_.search.revision = request.revision;
            ownSteps_ = 0;
            ownExpansions_ = 0;
            ownPending_ = 0;
            pendingLimit_ = changes ? changes->states().size() : 0;
            result_.pendingChangedStates = childPending_;
            if (failure == Phase::inProgress)
                accept(output.snapshot, scope);
            else
                fail(failure);
            healthy(scope);
        } else {
            prune(scope.episode, false);
            if (failure == Phase::inProgress)
                failure = output.problem;
        }
        account(scope, accepted);
        return {accepted                    ? Update::accepted
                : failure != output.problem ? Update::refused
                                            : output.disposition,
                accepted ? result_.search.status : failure,
                work.used() - scope.beforeWork};
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return failed(Phase::memoryLimit);
    } catch (const std::bad_alloc&) {
        return failed(Phase::allocationFailure);
    } catch (const std::overflow_error&) {
        return failed(Phase::numericRange);
    } catch (...) {
        return failed(Phase::callbackFailure);
    }
}
void Session::cancel() noexcept {
    using Phase = rgn::SearchStatus;
    if (result_.search.status != Phase::inProgress && result_.search.status != Phase::found
        && result_.search.status != Phase::noPath)
        return;
    auto result = definition_->dispatch.call(
        factory::OperationStatus::callbackFailure, [&](JNIEnv& env, jclass type, jobject) {
            return values::readValue<factory::OperationStatus>(
                env,
                checked(
                    env,
                    env.CallStaticObjectMethod(type, definition_->methods->cancel, lease_->get())));
        });
    fail(result == factory::OperationStatus::ready ? Phase::cancelled : queryStatus(result));
    result_.search.cost = 0;
}
rgn::SearchCopyStatus Session::copyPath(std::span<rgn::SearchPathStep> output) noexcept {
    using Copy = rgn::SearchCopyStatus;
    using Phase = rgn::SearchStatus;
    if (result_.search.status != Phase::found)
        return Copy::notReady;
    if (output.size() < result_.search.pathSize)
        return Copy::bufferTooSmall;
    const auto refused = [&] {
        return result_.search.status == Phase::workLimit ? Copy::workLimit
               : result_.search.status == Phase::stale   ? Copy::stale
                                                         : Copy::notReady;
    };
    try {
        Scope scope(*this, graph_, request_, *grant_, 0);
        scope.copyOnly = true;
        // P steps: O(P) staging/validation, O(P) scratch payload. The destination
        // receives no writes before every host output and endpoint is validated.
        if (!healthy(scope) || !grant_->consume(result_.search.pathSize)) {
            account(scope, true);
            healthy(scope);
            return refused();
        }
        std::pmr::vector<rgn::SearchPathStep> path(&scope.scratch);
        path.resize(result_.search.pathSize);
        scope.output = path;
        auto result = definition_->dispatch.call(
            factory::OperationStatus::callbackFailure, [&](JNIEnv& env, jclass type, jobject) {
                return values::readValue<factory::OperationStatus>(
                    env,
                    checked(env,
                            env.CallStaticObjectMethod(type,
                                                       definition_->methods->copy,
                                                       lease_->get(),
                                                       static_cast<jlong>(scope.token()),
                                                       static_cast<jlong>(path.size()))));
            });
        if (result != factory::OperationStatus::ready || scope.written != path.size())
            scope.fail(rgn::SearchSourceStatus::invalid);
        for (std::size_t i = 0; i < path.size(); ++i) {
            const auto& step = path[i];
            if (!std::isfinite(step.cost) || step.cost < 0
                || (!i && (step.state != request_.initial || step.action || step.cost != 0))
                || (i && (!step.action || step.cost < path[i - 1].cost)))
                scope.fail(rgn::SearchSourceStatus::invalid);
        }
        if (path.back().state != request_.terminal || path.back().cost != result_.search.cost)
            scope.fail(rgn::SearchSourceStatus::invalid);
        account(scope, true);
        if (!healthy(scope) || result_.search.status != Phase::found)
            return result_.search.status == Phase::workLimit ? Copy::workLimit
                   : result_.search.status == Phase::stale   ? Copy::stale
                                                             : Copy::notReady;
        std::copy(path.begin(), path.end(), output.begin());
        return Copy::copied;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        fail(Phase::memoryLimit);
    } catch (const std::bad_alloc&) {
        fail(Phase::allocationFailure);
    } catch (...) {
        fail(Phase::callbackFailure);
    }
    return Copy::notReady;
}
}
