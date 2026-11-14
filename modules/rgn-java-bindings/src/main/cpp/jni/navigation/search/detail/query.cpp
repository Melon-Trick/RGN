// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "query.h"
#include "factory_values.h"
#include "factory_methods.h"
#include <cmath>
#include <limits>

namespace rgn_java::jni::navigation::factory {
namespace {
thread_local Scope* activeScope{};
rgn::SearchStatus fromOperation(OperationStatus status) noexcept {
    using enum OperationStatus;
    switch (status) {
        case ready:
            return rgn::SearchStatus::inProgress;
        case workLimit:
            return rgn::SearchStatus::workLimit;
        case memoryLimit:
            return rgn::SearchStatus::memoryLimit;
        case allocationFailure:
            return rgn::SearchStatus::allocationFailure;
        case callbackFailure:
            return rgn::SearchStatus::callbackFailure;
        case unsupported:
            return rgn::SearchStatus::unsupported;
        case stale:
            return rgn::SearchStatus::stale;
        case cancelled:
            return rgn::SearchStatus::cancelled;
        case numericRange:
            return rgn::SearchStatus::numericRange;
        default:
            return rgn::SearchStatus::invalidSource;
    }
}
}
Definition::Definition(JNIEnv& env, jobject callback)
    : dispatch(env, callback, values::callbackClass, 64),
      methods(std::make_unique<values::MethodIds>(env, dispatch)) {
    auto type = checked(env, env.FindClass("rgn/navigation/search/SearchAlgorithm"));
    requireInstance(env, callback, type);
    env.DeleteLocalRef(type);
}
Definition::~Definition() = default;
std::size_t Definition::controlBytes() noexcept {
    return sizeof(Definition) + sizeof(values::MethodIds);
}

bool CallbackMemory::visit(std::size_t bytes) noexcept {
    if (failure_ != ResourceFailure::none)
        return false;
    if (bytes > maximum_ - visited_ - resident_) {
        failure_ = ResourceFailure::memoryLimit;
        return false;
    }
    visited_ += bytes;
    return true;
}
void* CallbackMemory::do_allocate(std::size_t bytes, std::size_t alignment) {
    // V visited bytes + R live scratch/metadata share one cap. O(1) accounting
    // per visit/allocate/free; upstream and VM work are excluded. Releasing
    // scratch does not refund visited conversion bytes or the work grant.
    if (failure_ != ResourceFailure::none || bytes > maximum_ - visited_ - resident_) {
        failure_ = ResourceFailure::memoryLimit;
        throw rgn::QuotaResource::LimitExceeded{};
    }
    try {
        auto* value = upstream_.allocate(bytes, alignment);
        resident_ += bytes;
        return value;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        failure_ = ResourceFailure::memoryLimit;
        throw;
    } catch (const std::bad_alloc&) {
        failure_ = ResourceFailure::allocationFailure;
        throw;
    }
}
void CallbackMemory::do_deallocate(void* value, std::size_t bytes, std::size_t alignment) {
    upstream_.deallocate(value, bytes, alignment);
    resident_ -= bytes;
}
Scope::Scope(Query& query, std::uint64_t maximum, std::size_t payload)
    : owner(query), memory(query.callbackBytes(), query.memory()), callbackMemory(memory),
      context{query.work(), callbackMemory}, previous(activeScope), maximumExpansions(maximum) {
    if (auto* parent = QueryScope::current())
        suspended.emplace(*parent);
    borrow.emplace(context);
    activeScope = this;
    (void)visit(payload);
}
Scope::Scope(Scope& parent)
    : owner(parent.owner), memory(0, parent.owner.memory()), callbackMemory(parent.callbackMemory),
      context{owner.work(), callbackMemory}, previous(activeScope), canQuery(false),
      canCreate(false), maximumExpansions(0) {
    if (auto* current = QueryScope::current())
        suspended.emplace(*current);
    borrow.emplace(context);
    activeScope = this;
}
Scope::~Scope() {
    activeScope = previous;
    borrow.reset();
    suspended.reset();
}
Scope* Scope::find(std::uint64_t token) {
    if (!activeScope || activeScope->token() != token
        || QueryScope::current() != &*activeScope->borrow) {
        if (activeScope)
            activeScope->fail(rgn::SearchSourceStatus::invalid);
        throw std::logic_error("Expired, suspended or foreign search scope");
    }
    return activeScope;
}
void Scope::conversionFailed(std::uint64_t token) noexcept {
    if (activeScope && activeScope->token() == token)
        activeScope->fail(rgn::SearchSourceStatus::callbackFailure);
}
std::uint64_t Scope::token() const noexcept {
    return static_cast<std::uint64_t>(borrow->token());
}
bool Scope::visit(std::size_t bytes) noexcept {
    if (!callbackMemory.visit(bytes)) {
        fail(rgn::SearchSourceStatus::memoryLimit);
        return false;
    }
    return status() == rgn::SearchSourceStatus::ready;
}
void Scope::fail(rgn::SearchSourceStatus status) noexcept {
    if (problem == rgn::SearchSourceStatus::ready)
        problem = status;
}
rgn::SearchSourceStatus Scope::status() const noexcept {
    if (owner.work().exhausted())
        return rgn::SearchSourceStatus::workLimit;
    if (problem != rgn::SearchSourceStatus::ready)
        return problem;
    switch (borrow->failure()) {
        case ResourceFailure::workLimit:
            return rgn::SearchSourceStatus::workLimit;
        case ResourceFailure::memoryLimit:
            return rgn::SearchSourceStatus::memoryLimit;
        case ResourceFailure::allocationFailure:
            return rgn::SearchSourceStatus::allocationFailure;
        case ResourceFailure::none:
            break;
    }
    switch (callbackMemory.failure()) {
        case ResourceFailure::memoryLimit:
            return rgn::SearchSourceStatus::memoryLimit;
        case ResourceFailure::allocationFailure:
            return rgn::SearchSourceStatus::allocationFailure;
        default:
            return rgn::SearchSourceStatus::ready;
    }
}
thread_local Delegating* Delegating::current{};
Delegating::Delegating(Ledger& input, std::uint64_t level, std::uint64_t slice)
    : ledger(input), depth(level), remaining(slice), previous(current) {
    current = this;
}
Delegating::~Delegating() {
    current = previous;
}

AlgorithmSnapshot snapshot(const rgn::SearchReport& value) noexcept {
    return {value.revision,
            value.status,
            value.pathSize,
            value.cost,
            value.statistics.states,
            value.statistics.queued,
            value.statistics.staleEntries};
}
rgn::SearchStatus queryStatus(rgn::SearchSourceStatus status) noexcept {
    using enum rgn::SearchSourceStatus;
    switch (status) {
        case ready:
            return rgn::SearchStatus::inProgress;
        case missingData:
            return rgn::SearchStatus::missingData;
        case unsupported:
            return rgn::SearchStatus::unsupported;
        case invalid:
            return rgn::SearchStatus::invalidSource;
        case workLimit:
            return rgn::SearchStatus::workLimit;
        case memoryLimit:
            return rgn::SearchStatus::memoryLimit;
        case stateLimit:
            return rgn::SearchStatus::stateLimit;
        case stale:
            return rgn::SearchStatus::stale;
        case allocationFailure:
            return rgn::SearchStatus::allocationFailure;
        case callbackFailure:
            return rgn::SearchStatus::callbackFailure;
        case numericRange:
            return rgn::SearchStatus::numericRange;
    }
    return rgn::SearchStatus::invalidSource;
}
OperationStatus operationStatus(rgn::SearchStatus status) noexcept {
    using enum rgn::SearchStatus;
    switch (status) {
        case inProgress:
        case found:
            return OperationStatus::ready;
        case noPath:
            return OperationStatus::refused;
        case workLimit:
            return OperationStatus::workLimit;
        case memoryLimit:
        case stateLimit:
        case frontierLimit:
            return OperationStatus::memoryLimit;
        case allocationFailure:
            return OperationStatus::allocationFailure;
        case callbackFailure:
            return OperationStatus::callbackFailure;
        case stale:
            return OperationStatus::stale;
        case unsupported:
            return OperationStatus::unsupported;
        case numericRange:
            return OperationStatus::numericRange;
        case cancelled:
            return OperationStatus::cancelled;
        default:
            return OperationStatus::invalid;
    }
}
Query::Query(std::shared_ptr<RegistryState> root,
             std::shared_ptr<Definition> definition,
             rgn::SearchSpace& source,
             rgn::SearchState initial,
             rgn::WorkBudget& work,
             rgn::SearchLimits limits,
             std::pmr::memory_resource& upstream)
    : root_(std::move(root)), definition_(std::move(definition)), source_(source),
      initial_(initial), work_(work), limits_(limits), memory_(limits.maximumBytes, upstream),
      workspace_(&memory_), localLedger_{root_->delegation},
      ledger_(Delegating::current ? Delegating::current->ledger : localLedger_),
      depth_(Delegating::current ? Delegating::current->depth : 0),
      creationExpansions_(Delegating::current ? Delegating::current->remaining
                                              : std::numeric_limits<std::uint64_t>::max()),
      children_(&memory_) {
    result_.revision = source_.revision();
    if (!result_.revision.identity || !result_.revision.revision) {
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
        if (!work_.consume(1)) {
            fail(rgn::SearchStatus::workLimit);
            return;
        }
        Scope scope(*this, creationExpansions_, sizeof(AlgorithmInput) + sizeof(AlgorithmSnapshot));
        if (scope.status() != rgn::SearchSourceStatus::ready) {
            settle(scope);
            return;
        }
        const auto value = definition_->dispatch.call(
            AlgorithmSnapshot{result_.revision, rgn::SearchStatus::callbackFailure, 0, 0, 0, 0, 0},
            [&](JNIEnv& env, jclass type, jobject algorithm) {
                auto input = values::copyValue(
                    env, AlgorithmInput{result_.revision, initial.value, limits_});
                auto created = checked(env,
                                       env.CallStaticObjectMethod(type,
                                                                  definition_->methods->create,
                                                                  algorithm,
                                                                  input,
                                                                  static_cast<jlong>(scope.token()),
                                                                  root_->life.get()));
                try {
                    GlobalReference lease(env, created);
                    auto data = checked(
                        env,
                        env.CallStaticObjectMethod(type, definition_->methods->initial, created));
                    auto report = values::readValue<AlgorithmSnapshot>(env, data);
                    lease_.emplace(std::move(lease));
                    return report;
                } catch (...) {
                    // The returned local survives until dispatch's outer frame ends.
                    // Roll back before that pop, preserving pending OOME/conversion
                    // errors without allocating another durable exception reference.
                    root_->retire(created);
                    throw;
                }
            });
        accept(value);
        settle(scope);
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
Query::~Query() {
    if (lease_) {
        root_->retire(lease_->get());
        lease_.reset();
    }
    children_.clear();
    if (retained_)
        --root_->liveQueries;
}
rgn::SearchReport Query::report() const noexcept {
    auto output = result_;
    output.statistics.work = work_.used();
    output.statistics.residentBytes = memory_.resident();
    output.statistics.peakBytes = memory_.peak();
    output.statistics.controlBytes = sizeof(Query) + childControl_;
    return output;
}
void Query::fail(rgn::SearchStatus status) noexcept {
    result_.status = status;
    result_.pathSize = 0;
}
bool Query::healthy() noexcept {
    if (source_.revision() != result_.revision)
        fail(rgn::SearchStatus::stale);
    else if (work_.exhausted())
        fail(rgn::SearchStatus::workLimit);
    else if (result_.status == rgn::SearchStatus::inProgress
             || result_.status == rgn::SearchStatus::found) {
        // A caught upstream QuotaResource refusal remains memoryLimit; the
        // nested resource's generic upstream-allocation flag must not relabel it.
        if (memory_.allocationFailed())
            fail(rgn::SearchStatus::allocationFailure);
        else if (memory_.exhausted())
            fail(rgn::SearchStatus::memoryLimit);
    }
    return result_.status == rgn::SearchStatus::inProgress
           || result_.status == rgn::SearchStatus::found;
}
void Query::accept(const AlgorithmSnapshot& value) noexcept {
    if (value.revision != result_.revision || !std::isfinite(value.cost) || value.cost < 0
        || value.staleEntries < result_.statistics.staleEntries || value.staleEntries > work_.used()
        || value.states > limits_.maximumStates || value.queued > limits_.maximumQueuedEntries
        || value.states < childStates_ || value.queued < childQueued_
        || (value.phase == rgn::SearchStatus::found
            && (!value.pathSize || value.pathSize > limits_.maximumStates))
        || (value.phase != rgn::SearchStatus::found && value.pathSize)) {
        fail(rgn::SearchStatus::invalidSource);
        return;
    }
    result_.status = value.phase;
    result_.pathSize = value.pathSize;
    result_.cost = value.cost;
    result_.statistics.states = value.states;
    result_.statistics.queued = value.queued;
    result_.statistics.staleEntries = value.staleEntries;
}
void Query::settle(const Scope& scope) noexcept {
    result_.statistics.sourceCalls += scope.sourceCalls;
    result_.statistics.expansions += scope.expansions;
    result_.statistics.generated += scope.generated;
    if (scope.status() != rgn::SearchSourceStatus::ready)
        fail(queryStatus(scope.status()));
    (void)healthy();
    if (result_.status == rgn::SearchStatus::noPath) {
        auto completeness = source_.exhaustionStatus();
        if (completeness != rgn::SearchSourceStatus::ready)
            fail(queryStatus(completeness));
    }
}
rgn::SearchReport Query::advance(std::uint64_t maximum) {
    if (result_.status != rgn::SearchStatus::inProgress || !maximum || !healthy())
        return report();
    try {
        Scope scope(*this, maximum, sizeof(AlgorithmSnapshot));
        if (scope.status() != rgn::SearchSourceStatus::ready || !work_.consume(1)) {
            settle(scope);
            return report();
        }
        auto value =
            definition_->dispatch.call(snapshot(result_), [&](JNIEnv& env, jclass type, jobject) {
                return values::readValue<AlgorithmSnapshot>(
                    env,
                    checked(env,
                            env.CallStaticObjectMethod(type,
                                                       definition_->methods->advance,
                                                       lease(),
                                                       static_cast<jlong>(scope.token()),
                                                       static_cast<jlong>(maximum))));
            });
        if (auto* call = Call::current(); call && call->failed())
            fail(rgn::SearchStatus::callbackFailure);
        else
            accept(value);
        settle(scope);
        return report();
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
void Query::cancel() noexcept {
    if (result_.status != rgn::SearchStatus::inProgress)
        return;
    const auto code = definition_->dispatch.call(
        OperationStatus::callbackFailure, [&](JNIEnv& env, jclass type, jobject) {
            return values::readValue<OperationStatus>(
                env,
                checked(env,
                        env.CallStaticObjectMethod(type, definition_->methods->cancel, lease())));
        });
    fail(code == OperationStatus::ready || code == OperationStatus::cancelled
             ? rgn::SearchStatus::cancelled
             : fromOperation(code));
}
rgn::SearchCopyStatus Query::copyFailure() const noexcept {
    return result_.status == rgn::SearchStatus::workLimit ? rgn::SearchCopyStatus::workLimit
           : result_.status == rgn::SearchStatus::stale   ? rgn::SearchCopyStatus::stale
                                                          : rgn::SearchCopyStatus::notReady;
}
rgn::SearchCopyStatus Query::copyPath(std::span<rgn::SearchPathStep> output) noexcept {
    if (result_.status != rgn::SearchStatus::found)
        return rgn::SearchCopyStatus::notReady;
    if (output.size() < result_.pathSize)
        return rgn::SearchCopyStatus::bufferTooSmall;
    try {
        if (!healthy())
            return copyFailure();
        if (!work_.consume(result_.pathSize)) {
            fail(rgn::SearchStatus::workLimit);
            return copyFailure();
        }
        // P steps: O(P) staging/validation, O(P) temporary payload under the query
        // cap. No caller writes before complete validation. Host/JVM/allocator
        // work is excluded; output consumes the original grant, without retries.
        std::pmr::vector<rgn::SearchPathStep> path(&memory_);
        path.resize(result_.pathSize);
        {
            Scope scope(*this, 0, sizeof(AlgorithmSnapshot));
            scope.canCreate = false;
            scope.output = path;
            if (scope.status() != rgn::SearchSourceStatus::ready) {
                settle(scope);
                return copyFailure();
            }
            auto code = definition_->dispatch.call(
                OperationStatus::callbackFailure, [&](JNIEnv& env, jclass type, jobject) {
                    return values::readValue<OperationStatus>(
                        env,
                        checked(env,
                                env.CallStaticObjectMethod(type,
                                                           definition_->methods->copy,
                                                           lease(),
                                                           static_cast<jlong>(scope.token()),
                                                           static_cast<jlong>(path.size()))));
                });
            if (code != OperationStatus::ready || scope.written != path.size())
                fail(code == OperationStatus::ready ? rgn::SearchStatus::invalidSource
                                                    : fromOperation(code));
            settle(scope);
        }
        if (!healthy() || result_.status != rgn::SearchStatus::found)
            return copyFailure();
        for (std::size_t i = 0; i < path.size(); ++i) {
            const auto& step = path[i];
            if (!std::isfinite(step.cost) || step.cost < 0
                || (!i && (step.state != initial_ || step.action || step.cost != 0))
                || (i && (!step.action || step.cost < path[i - 1].cost))) {
                fail(rgn::SearchStatus::invalidSource);
                return copyFailure();
            }
        }
        if (path.back().cost != result_.cost) {
            fail(rgn::SearchStatus::invalidSource);
            return copyFailure();
        }
        {
            Scope scope(*this, 0, sizeof(rgn::SearchEvaluation));
            scope.canCreate = false;
            auto goal = evaluate(scope, path.back().state);
            if (goal.status == rgn::SearchSourceStatus::ready && !goal.goal)
                scope.fail(rgn::SearchSourceStatus::invalid);
            settle(scope);
        }
        if (!healthy() || result_.status != rgn::SearchStatus::found)
            return copyFailure();
        std::copy(path.begin(), path.end(), output.begin());
        return rgn::SearchCopyStatus::copied;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        fail(rgn::SearchStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        fail(rgn::SearchStatus::allocationFailure);
    } catch (const std::overflow_error&) {
        fail(rgn::SearchStatus::numericRange);
    } catch (...) {
        fail(rgn::SearchStatus::callbackFailure);
    }
    return copyFailure();
}
}
