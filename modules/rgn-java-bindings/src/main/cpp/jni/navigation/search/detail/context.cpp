// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "query.h"
#include "../../../support/text.h"
#include "factory_values.h"
#include "factory_methods.h"
#include <bit>
#include <cmath>
#include <limits>

namespace rgn_java::jni::navigation::factory {
namespace {
struct Busy {
    Scope& scope;
    // Native services may synchronously enter a new host callback. Preserve the
    // parent's allocations, but suspend its token for that downstream call.
    // Scope access is restored only after the downstream scope has expired.
    std::optional<SuspendedQueryScope> suspended;
    explicit Busy(Scope& value, bool suspend = true) : scope(value) {
        if (suspend)
            suspended.emplace(*value.borrow);
        scope.busy = true;
    }
    ~Busy() {
        scope.busy = false;
    }
};
bool sourceReady(Scope& scope) {
    if (!scope.canQuery || scope.busy) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return false;
    }
    return scope.status() == rgn::SearchSourceStatus::ready;
}
AlgorithmSnapshot failedSnapshot(Scope& scope) {
    auto value = snapshot(scope.owner.report());
    value.phase = queryStatus(scope.status());
    value.pathSize = 0;
    return value;
}
class Consumer final : public rgn::SearchTransitionSink {
public:
    Consumer(Scope& scope, jobject callback) : scope_(scope), callback_(callback) {}
    bool offer(const rgn::SearchTransition& value) override {
        if (stopped_ || scope_.status() != rgn::SearchSourceStatus::ready)
            return false;
        if (!std::isfinite(value.cost) || value.cost < 0) {
            scope_.fail(rgn::SearchSourceStatus::invalid);
            return false;
        }
        if (!scope_.visit(sizeof(value)) || !scope_.owner.work().consume(1))
            return false;
        ++scope_.generated;
        Scope borrowed(scope_);
        const auto& definition = scope_.owner.definition();
        const bool accepted =
            definition.dispatch.call(false, [&](JNIEnv& env, jclass type, jobject) {
                auto input = values::copyValue(env, value);
                const auto result =
                    env.CallStaticBooleanMethod(type,
                                                definition.methods->consumer,
                                                callback_,
                                                input,
                                                static_cast<jlong>(borrowed.token()));
                pending(env);
                return result == JNI_TRUE;
            });
        if (borrowed.status() != rgn::SearchSourceStatus::ready)
            scope_.fail(borrowed.status());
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
    bool stopped_{};
};
}
rgn::SearchEvaluation Query::evaluate(Scope& scope, rgn::SearchState state) {
    if (!sourceReady(scope) || !scope.visit(sizeof(state) + sizeof(rgn::SearchEvaluation))
        || !work_.consume(1))
        return {scope.status(), false, 0};
    ++scope.sourceCalls;
    const Busy busy(scope);
    rgn::SearchEvaluation value{rgn::SearchSourceStatus::callbackFailure, false, 0};
    try {
        rgn::WorkContext context{work_, memory_};
        value = source_.evaluate(state, context);
        if (value.status == rgn::SearchSourceStatus::ready
            && (!std::isfinite(value.heuristic) || value.heuristic < 0
                || (value.goal && value.heuristic != 0)))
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
rgn::SearchSourceStatus
Query::expand(Scope& scope, rgn::SearchState state, CallbackInput callback) {
    if (!sourceReady(scope))
        return scope.status();
    if (scope.expansions >= scope.maximumExpansions) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return scope.status();
    }
    if (!scope.visit(sizeof(state)) || !work_.consume(1))
        return scope.status();
    ++scope.sourceCalls;
    ++scope.expansions;
    const Busy busy(scope);
    try {
        Consumer consumer(scope, callback.value);
        rgn::WorkContext context{work_, memory_};
        auto status = source_.expand(state, consumer, context);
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
rgn::SearchSourceStatus Query::exhaustion(Scope& scope) {
    if (!sourceReady(scope))
        return scope.status();
    const Busy busy(scope);
    const auto status = source_.exhaustionStatus();
    if (status != rgn::SearchSourceStatus::ready)
        scope.fail(status);
    return scope.status();
}
std::uintptr_t Query::workspace(Scope& scope, std::size_t bytes, std::size_t alignment) {
    if (!bytes || !std::has_single_bit(alignment)) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return 0;
    }
    if (scope.status() != rgn::SearchSourceStatus::ready || !scope.visit(sizeof(std::uintptr_t)))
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
Query::Child* Query::findChild(Scope& scope, std::uint64_t id) {
    // Q bounded children: O(Q) lookup, O(1) extra storage. Aliases are identities
    // within this parent, never addresses supplied by Java. Stable list payload
    // uses the parent's quota; nested query/VM/allocator costs are separate.
    for (auto& child : children_)
        if (child.id == id)
            return &child;
    scope.fail(rgn::SearchSourceStatus::invalid);
    return nullptr;
}
void Query::account(Scope& scope, const rgn::SearchReport& before, const rgn::SearchReport& after) {
    // Q children: O(1) cached aggregate updates instead of rescanning all child
    // reports on each parent snapshot. Native queries own their counters; source
    // calls/expansions/generated are settled once from each operation's delta.
    childStates_ = childStates_ - before.statistics.states + after.statistics.states;
    childQueued_ = childQueued_ - before.statistics.queued + after.statistics.queued;
    childControl_ = childControl_ - before.statistics.controlBytes + after.statistics.controlBytes;
    scope.sourceCalls += after.statistics.sourceCalls - before.statistics.sourceCalls;
    scope.expansions += after.statistics.expansions - before.statistics.expansions;
    scope.generated += after.statistics.generated - before.statistics.generated;
    using enum rgn::SearchStatus;
    switch (after.status) {
        case inProgress:
        case found:
        case noPath:
        case cancelled:
            break;
        case stateLimit:
            scope.fail(rgn::SearchSourceStatus::stateLimit);
            break;
        case frontierLimit:
        case memoryLimit:
            scope.fail(rgn::SearchSourceStatus::memoryLimit);
            break;
        case workLimit:
            scope.fail(rgn::SearchSourceStatus::workLimit);
            break;
        case allocationFailure:
            scope.fail(rgn::SearchSourceStatus::allocationFailure);
            break;
        case stale:
            scope.fail(rgn::SearchSourceStatus::stale);
            break;
        case missingData:
            scope.fail(rgn::SearchSourceStatus::missingData);
            break;
        case unsupported:
            scope.fail(rgn::SearchSourceStatus::unsupported);
            break;
        case numericRange:
            scope.fail(rgn::SearchSourceStatus::numericRange);
            break;
        case invalidSource:
            scope.fail(rgn::SearchSourceStatus::invalid);
            break;
        default:
            scope.fail(rgn::SearchSourceStatus::callbackFailure);
            break;
    }
}
DelegateBuild Query::createChild(Scope& scope, TextInput input, rgn::SearchLimits limits) {
    auto refused = [&] {
        return DelegateBuild{
            operationStatus(queryStatus(scope.status())), 0, failedSnapshot(scope)};
    };
    if (!sourceReady(scope))
        return refused();
    if (!scope.canCreate) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return refused();
    }
    const auto& caps = ledger_.limits;
    if (ledger_.created >= caps.maximumQueries || depth_ >= caps.maximumDepth
        || limits.maximumStates > limits_.maximumStates - reservedStates_
        || limits.maximumQueuedEntries > limits_.maximumQueuedEntries - reservedQueued_
        || limits.maximumBytes > limits_.maximumBytes) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
        return refused();
    }
    if (nextChild_ == static_cast<std::uint64_t>(std::numeric_limits<jlong>::max())) {
        scope.fail(rgn::SearchSourceStatus::numericRange);
        return refused();
    }
    if (!scope.visit(sizeof(DelegateBuild)) || !work_.consume(1))
        return refused();
    try {
        auto* call = Call::current();
        if (!call)
            throw std::logic_error("Delegation requires its owner call");
        auto key = readText(
            call->environment(), input.value, caps.maximumKeyBytes, &work_, scope.callbackMemory);
        if (key.empty()) {
            scope.fail(rgn::SearchSourceStatus::invalid);
            return refused();
        }
        ++ledger_.created;
        reservedStates_ += limits.maximumStates;
        reservedQueued_ += limits.maximumQueuedEntries;
        auto id = nextChild_++;
        children_.push_back({id, {}});
        try {
            const Busy busy(scope);
            const Delegating frame(ledger_, depth_ + 1, scope.maximumExpansions - scope.expansions);
            auto result = root_->registry.create(std::string_view(key.data(), key.size()),
                                                 source_,
                                                 initial_,
                                                 work_,
                                                 limits,
                                                 memory_);
            if (result.status != rgn::SearchCreationStatus::ready) {
                children_.pop_back();
                scope.fail(result.status == rgn::SearchCreationStatus::unknownStrategy
                               ? rgn::SearchSourceStatus::unsupported
                           : result.status == rgn::SearchCreationStatus::allocationFailure
                               ? rgn::SearchSourceStatus::allocationFailure
                               : rgn::SearchSourceStatus::callbackFailure);
                return refused();
            }
            children_.back().query = std::move(result.query);
            const auto report = children_.back().query->report();
            account(scope, {}, report);
            return {OperationStatus::ready, id, snapshot(report)};
        } catch (...) {
            children_.pop_back();
            throw;
        }
    } catch (const TextError& error) {
        scope.fail(error.failure == TextFailure::invalid ? rgn::SearchSourceStatus::invalid
                   : error.failure == TextFailure::workLimit
                       ? rgn::SearchSourceStatus::workLimit
                       : rgn::SearchSourceStatus::memoryLimit);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    return refused();
}
AlgorithmSnapshot
Query::child(Scope& scope, std::uint64_t id, std::optional<std::uint64_t> maximum, bool cancel) {
    if (!sourceReady(scope))
        return failedSnapshot(scope);
    auto* value = findChild(scope, id);
    if (!value)
        return failedSnapshot(scope);
    if (maximum && *maximum > scope.maximumExpansions - scope.expansions) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return failedSnapshot(scope);
    }
    if (!scope.visit(sizeof(AlgorithmSnapshot)))
        return failedSnapshot(scope);
    const Busy busy(scope);
    const auto before = value->query->report();
    if (cancel)
        value->query->cancel();
    else if (maximum)
        (void)value->query->advance(*maximum);
    const auto after = value->query->report();
    account(scope, before, after);
    return snapshot(after);
}
OperationStatus
Query::copyChild(Scope& scope, std::uint64_t id, CallbackInput output, std::uint64_t expected) {
    if (!sourceReady(scope))
        return operationStatus(queryStatus(scope.status()));
    auto* value = findChild(scope, id);
    if (!value)
        return OperationStatus::invalid;
    const auto before = value->query->report();
    if (before.status != rgn::SearchStatus::found || expected != before.pathSize)
        return OperationStatus::refused;
    const Busy busy(scope, false);
    try {
        // P steps: O(P) native staging under parent memory. Emit only a complete
        // validated child copy; each JVM conversion also uses the callback ledger.
        // Child search/copy, host sink and allocator work are excluded here.
        std::pmr::vector<rgn::SearchPathStep> path(&memory_);
        path.resize(before.pathSize);
        rgn::SearchCopyStatus copied;
        {
            const SuspendedQueryScope suspended(*scope.borrow);
            copied = value->query->copyPath(path);
        }
        const auto after = value->query->report();
        account(scope, before, after);
        if (copied != rgn::SearchCopyStatus::copied)
            return after.status == rgn::SearchStatus::found ? OperationStatus::refused
                                                            : operationStatus(after.status);
        for (const auto& step : path) {
            if (!scope.visit(sizeof(step)))
                return operationStatus(queryStatus(scope.status()));
            const bool accepted =
                definition_->dispatch.call(false, [&](JNIEnv& env, jclass type, jobject) {
                    auto input = values::copyValue(env, step);
                    const auto result = env.CallStaticBooleanMethod(
                        type, definition_->methods->sink, output.value, input);
                    pending(env);
                    return result == JNI_TRUE;
                });
            if (!accepted) {
                scope.fail(rgn::SearchSourceStatus::invalid);
                return OperationStatus::refused;
            }
        }
        return OperationStatus::ready;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    return operationStatus(queryStatus(scope.status()));
}
rgn::SearchEvaluation evaluate(std::uint64_t token, rgn::SearchState state) {
    auto* scope = Scope::find(token);
    return scope->owner.evaluate(*scope, state);
}
rgn::SearchSourceStatus
expand(std::uint64_t token, rgn::SearchState state, CallbackInput consumer) {
    auto* scope = Scope::find(token);
    return scope->owner.expand(*scope, state, consumer);
}
rgn::SearchSourceStatus exhaustion(std::uint64_t token) {
    auto* scope = Scope::find(token);
    return scope->owner.exhaustion(*scope);
}
WorkspaceAddress workspace(std::uint64_t token, std::size_t bytes, std::size_t alignment) {
    auto* scope = Scope::find(token);
    return {scope->owner.workspace(*scope, bytes, alignment)};
}
OperationStatus failure(std::uint64_t token) {
    return operationStatus(queryStatus(Scope::find(token)->status()));
}
void failedConversion(std::uint64_t token) noexcept {
    Scope::conversionFailed(token);
}
bool offer(std::uint64_t token, rgn::SearchPathStep step) {
    auto* scope = Scope::find(token);
    if (scope->output.empty() || scope->stopped || scope->written >= scope->output.size()) {
        scope->stopped = true;
        scope->fail(rgn::SearchSourceStatus::invalid);
        return false;
    }
    if (!scope->visit(sizeof(step)))
        return false;
    scope->output[scope->written++] = step;
    return true;
}
DelegateBuild delegate(std::uint64_t token, TextInput key, rgn::SearchLimits limits) {
    auto* scope = Scope::find(token);
    return scope->owner.createChild(*scope, key, limits);
}
AlgorithmSnapshot readDelegate(std::uint64_t token, std::uint64_t id) {
    auto* scope = Scope::find(token);
    return scope->owner.child(*scope, id, {}, false);
}
AlgorithmSnapshot advanceDelegate(std::uint64_t token, std::uint64_t id, std::uint64_t maximum) {
    auto* scope = Scope::find(token);
    return scope->owner.child(*scope, id, maximum, false);
}
AlgorithmSnapshot cancelDelegate(std::uint64_t token, std::uint64_t id) {
    auto* scope = Scope::find(token);
    return scope->owner.child(*scope, id, {}, true);
}
OperationStatus
copyDelegate(std::uint64_t token, std::uint64_t id, CallbackInput output, std::uint64_t expected) {
    auto* scope = Scope::find(token);
    return scope->owner.copyChild(*scope, id, output, expected);
}
OperationStatus reject(std::uint64_t token) {
    Scope::find(token)->fail(rgn::SearchSourceStatus::invalid);
    return OperationStatus::invalid;
}
}
