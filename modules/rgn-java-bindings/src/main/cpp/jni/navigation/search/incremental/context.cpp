// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "incremental_values.h"
#include "incremental_methods.h"
#include <bit>
#include <cmath>

namespace rgn_java::jni::navigation::incremental {
namespace {
thread_local Scope* activeScope{};
}
thread_local Creating* Creating::current{};
Creating::Creating(factory::Ledger& input, std::uint64_t level, std::uint64_t& remaining)
    : ledger(input), depth(level), steps(remaining), previous(current) {
    current = this;
}
Creating::~Creating() {
    current = previous;
}
Scope::Scope(Session& input,
             std::shared_ptr<const rgn::RevisableSearchGraph> view,
             rgn::IncrementalSearchRequest query,
             rgn::WorkBudget& work,
             std::uint64_t maximum,
             std::optional<Operation> kind,
             const rgn::SearchChangeSet* batch,
             bool inherit)
    : owner(input), graph(std::move(view)), request(query), grant(work),
      scratch(input.limits().maximumScratchBytes, input.upstream()),
      localWire(input.callbackBytes(), scratch), wire(localWire), context{grant, wire},
      previous(activeScope), changes(batch), operation(kind), localSteps(maximum),
      steps(inherit && Creating::current ? &Creating::current->steps : &localSteps),
      beforeWork(work.used()), episode(input.report().episode + (kind ? 1 : 0)) {
    if (auto* parent = QueryScope::current())
        suspended.emplace(*parent);
    borrow.emplace(context);
    activeScope = this;
}
Scope::Scope(Scope& parent)
    : owner(parent.owner), graph(parent.graph), request(parent.request), grant(parent.grant),
      scratch(0, parent.scratch), localWire(0, scratch), wire(parent.wire), context{grant, wire},
      previous(activeScope), changes(nullptr), operation(parent.operation), localSteps(0),
      steps(parent.steps), beforeWork(grant.used()), episode(parent.episode), canQuery(false) {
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
Scope& Scope::find(std::uint64_t token) {
    if (!activeScope || activeScope->token() != token
        || QueryScope::current() != &*activeScope->borrow) {
        if (activeScope) {
            activeScope->fail(rgn::SearchSourceStatus::invalid);
            factory::raiseScopeRefusal();
        }
        throw std::logic_error("Expired, suspended or foreign incremental scope");
    }
    return *activeScope;
}
void Scope::conversionFailed(std::uint64_t token) noexcept {
    if (activeScope && activeScope->token() == token)
        activeScope->fail(rgn::SearchSourceStatus::callbackFailure);
}
bool Scope::visit(std::size_t bytes) noexcept {
    if (!wire.visit(bytes))
        fail(rgn::SearchSourceStatus::memoryLimit);
    return status() == rgn::SearchSourceStatus::ready;
}
bool Scope::ready(bool inCopy) {
    if (!canQuery || busy || (copyOnly && !inCopy)) {
        fail(rgn::SearchSourceStatus::invalid);
        return false;
    }
    return status() == rgn::SearchSourceStatus::ready;
}
void Scope::fail(rgn::SearchSourceStatus code) noexcept {
    if (problem == rgn::SearchSourceStatus::ready)
        problem = code;
}
rgn::SearchSourceStatus Scope::status() const noexcept {
    using Status = rgn::SearchSourceStatus;
    if (grant.exhausted())
        return Status::workLimit;
    if (problem != Status::ready)
        return problem;
    switch (borrow->failure()) {
        case ResourceFailure::workLimit:
            return Status::workLimit;
        case ResourceFailure::memoryLimit:
            return Status::memoryLimit;
        case ResourceFailure::allocationFailure:
            return Status::allocationFailure;
        default:
            break;
    }
    if (wire.failure() == ResourceFailure::memoryLimit || scratch.exhausted())
        return Status::memoryLimit;
    if (wire.failure() == ResourceFailure::allocationFailure || scratch.allocationFailed())
        return Status::allocationFailure;
    return Status::ready;
}
std::uint64_t Scope::token() const noexcept {
    return static_cast<std::uint64_t>(borrow->token());
}
NativeCall::NativeCall(Scope& value, bool mask) : scope(value) {
    if (mask)
        suspended.emplace(*value.borrow);
    scope.busy = true;
}
NativeCall::~NativeCall() {
    scope.busy = false;
}
rgn::SearchPresence Session::presence(Scope& scope, rgn::SearchState state) {
    if (!scope.ready(true) || !scope.visit(sizeof(state) + sizeof(rgn::SearchPresence))
        || !scope.grant.consume(1))
        return {scope.status(), false};
    const NativeCall call(scope);
    ++scope.sourceCalls;
    rgn::SearchPresence value{rgn::SearchSourceStatus::callbackFailure, false};
    try {
        rgn::WorkContext work{scope.grant, scope.scratch};
        value = scope.graph->presence(state, work);
        if (value.status != rgn::SearchSourceStatus::ready)
            scope.fail(value.status);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    value.status = scope.status();
    return value;
}
rgn::SearchBound Session::estimate(Scope& scope, rgn::SearchState from, rgn::SearchState to) {
    if (!scope.ready(true) || !scope.visit(sizeof(from) + sizeof(to) + sizeof(rgn::SearchBound))
        || !scope.grant.consume(1))
        return {scope.status(), 0};
    const NativeCall call(scope);
    ++scope.sourceCalls;
    rgn::SearchBound value{rgn::SearchSourceStatus::callbackFailure, 0};
    try {
        rgn::WorkContext work{scope.grant, scope.scratch};
        value = scope.graph->estimate(from, to, work);
        if (value.status == rgn::SearchSourceStatus::ready
            && (!std::isfinite(value.value) || value.value < 0 || (from == to && value.value != 0)))
            value.status = rgn::SearchSourceStatus::invalid;
        if (value.status != rgn::SearchSourceStatus::ready)
            scope.fail(value.status);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    value.status = scope.status();
    return value;
}
namespace {
class Consumer final : public rgn::SearchArcSink {
public:
    Consumer(Scope& input, jobject callback, rgn::SearchState state, rgn::SearchAdjacency direction)
        : scope_(input), callback_(callback), state_(state), direction_(direction) {}
    bool offer(const rgn::SearchArc& arc) override {
        if (stopped_ || scope_.status() != rgn::SearchSourceStatus::ready)
            return false;
        if (!std::isfinite(arc.cost) || arc.cost < 0
            || (direction_ == rgn::SearchAdjacency::outgoing ? arc.from != state_
                                                             : arc.target != state_)) {
            scope_.fail(rgn::SearchSourceStatus::invalid);
            return false;
        }
        if (!scope_.visit(sizeof(arc)) || !scope_.grant.consume(1))
            return false;
        ++scope_.generated;
        Scope child(scope_);
        const auto& definition = scope_.owner.definition();
        bool accepted = definition.dispatch.call(false, [&](JNIEnv& env, jclass type, jobject) {
            auto input = values::copyValue(env, arc);
            auto result = env.CallStaticBooleanMethod(type,
                                                      definition.methods->consumer,
                                                      callback_,
                                                      input,
                                                      static_cast<jlong>(child.token()));
            pending(env);
            return result == JNI_TRUE;
        });
        if (child.status() != rgn::SearchSourceStatus::ready)
            scope_.fail(child.status());
        if (!accepted) {
            stopped_ = true;
            scope_.fail(Call::current() && Call::current()->failed()
                            ? rgn::SearchSourceStatus::callbackFailure
                            : rgn::SearchSourceStatus::stateLimit);
        }
        return accepted && scope_.status() == rgn::SearchSourceStatus::ready;
    }

private:
    Scope& scope_;
    jobject callback_;
    const rgn::SearchState state_;
    const rgn::SearchAdjacency direction_;
    bool stopped_{};
};
}
rgn::SearchSourceStatus Session::arcs(Scope& scope,
                                      rgn::SearchState state,
                                      rgn::SearchAdjacency direction,
                                      factory::CallbackInput target) {
    if (!scope.ready() || !scope.visit(sizeof(state) + sizeof(direction))
        || !scope.grant.consume(1))
        return scope.status();
    const NativeCall call(scope);
    ++scope.sourceCalls;
    try {
        Consumer consumer(scope, target.value, state, direction);
        rgn::WorkContext work{scope.grant, scope.scratch};
        auto status = scope.graph->arcs(state, direction, consumer, work);
        if (status != rgn::SearchSourceStatus::ready)
            scope.fail(status);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    return scope.status();
}
std::uintptr_t Session::workspace(Scope& scope, std::size_t bytes, std::size_t alignment) {
    if (!bytes || !std::has_single_bit(alignment)) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return 0;
    }
    if (!scope.visit(sizeof(std::uintptr_t)))
        return 0;
    try {
        return reinterpret_cast<std::uintptr_t>(workspace_.allocate(bytes, alignment));
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    return 0;
}
rgn::SearchPresence presence(std::uint64_t token, rgn::SearchState state) {
    auto& scope = Scope::find(token);
    return scope.owner.presence(scope, state);
}
rgn::SearchBound estimate(std::uint64_t token, rgn::SearchState from, rgn::SearchState to) {
    auto& scope = Scope::find(token);
    return scope.owner.estimate(scope, from, to);
}
rgn::SearchSourceStatus arcs(std::uint64_t token,
                             rgn::SearchState state,
                             rgn::SearchAdjacency direction,
                             factory::CallbackInput consumer) {
    auto& scope = Scope::find(token);
    return scope.owner.arcs(scope, state, direction, consumer);
}
rgn::SearchSourceStatus exhaustion(std::uint64_t token) {
    auto& scope = Scope::find(token);
    if (scope.ready(true)) {
        const NativeCall call(scope);
        auto code = scope.graph->exhaustionStatus();
        if (code != rgn::SearchSourceStatus::ready)
            scope.fail(code);
    }
    return scope.status();
}
factory::WorkspaceAddress workspace(std::uint64_t token, std::size_t bytes, std::size_t alignment) {
    auto& scope = Scope::find(token);
    return {scope.owner.workspace(scope, bytes, alignment)};
}
factory::OperationStatus failure(std::uint64_t token) {
    return factory::operationStatus(factory::queryStatus(Scope::find(token).status()));
}
rgn::SearchState changedState(std::uint64_t token, std::size_t index) {
    auto& scope = Scope::find(token);
    if (!scope.ready() || !scope.operation || !scope.changes
        || index >= scope.changes->states().size()) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        throw std::out_of_range("Changed state outside its mutation batch");
    }
    if (!scope.grant.consume(1))
        return {};
    return scope.changes->states()[index];
}
std::uint64_t remainingSteps(std::uint64_t token) {
    auto& scope = Scope::find(token);
    return scope.ready() ? *scope.steps : 0;
}
bool offer(std::uint64_t token, rgn::SearchPathStep step) {
    auto& scope = Scope::find(token);
    if (!scope.copyOnly || scope.written >= scope.output.size() || !scope.visit(sizeof(step))) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return false;
    }
    scope.output[scope.written++] = step;
    return true;
}
void failedConversion(std::uint64_t token) noexcept {
    Scope::conversionFailed(token);
}
factory::OperationStatus reject(std::uint64_t token) {
    Scope::find(token).fail(rgn::SearchSourceStatus::invalid);
    return factory::OperationStatus::invalid;
}
}
