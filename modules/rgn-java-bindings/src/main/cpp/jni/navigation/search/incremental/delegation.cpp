// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "../../../support/text.h"
#include "incremental_values.h"
#include "incremental_methods.h"
#include <limits>
#include <vector>

namespace rgn_java::jni::navigation::incremental {
namespace {
DelegateReport failed(Scope& scope) {
    return {factory::operationStatus(factory::queryStatus(scope.status())),
            0,
            scope.owner.report(),
            scope.grant.used()};
}
void latch(Scope& scope, rgn::SearchStatus phase) {
    using enum rgn::SearchStatus;
    switch (phase) {
        case inProgress:
        case found:
        case noPath:
        case cancelled:
            return;
        case workLimit:
            scope.fail(rgn::SearchSourceStatus::workLimit);
            return;
        case memoryLimit:
        case frontierLimit:
            scope.fail(rgn::SearchSourceStatus::memoryLimit);
            return;
        case stateLimit:
            scope.fail(rgn::SearchSourceStatus::stateLimit);
            return;
        case stale:
            scope.fail(rgn::SearchSourceStatus::stale);
            return;
        case missingData:
            scope.fail(rgn::SearchSourceStatus::missingData);
            return;
        case unsupported:
            scope.fail(rgn::SearchSourceStatus::unsupported);
            return;
        case invalidSource:
            scope.fail(rgn::SearchSourceStatus::invalid);
            return;
        case numericRange:
            scope.fail(rgn::SearchSourceStatus::numericRange);
            return;
        case allocationFailure:
            scope.fail(rgn::SearchSourceStatus::allocationFailure);
            return;
        case callbackFailure:
            scope.fail(rgn::SearchSourceStatus::callbackFailure);
            return;
    }
}
}
Session::Child* Session::findChild(Scope& scope, std::uint64_t id) {
    // Q bounded descendants: O(Q) lookup, O(1) temporary controls. IDs belong to
    // this parent and are never supplied native addresses. Metadata uses PMR.
    for (auto& child : children_)
        if (child.id == id)
            return &child;
    scope.fail(rgn::SearchSourceStatus::invalid);
    return nullptr;
}
Session::Children::iterator Session::eraseChild(Children::iterator it) noexcept {
    reservedStates_ -= it->limits.maximumStates;
    reservedQueued_ -= it->limits.maximumQueuedEntries;
    childStates_ -= it->cached.search.statistics.states;
    childQueued_ -= it->cached.search.statistics.queued;
    childControl_ -= it->cached.search.statistics.controlBytes;
    childPending_ -= it->pendingTracked;
    auto next = children_.erase(it);
    result_.pendingChangedStates =
        ownPending_ <= std::numeric_limits<std::size_t>::max() - childPending_
            ? ownPending_ + childPending_
            : 0;
    return next;
}
void Session::prune(std::uint64_t episode, bool keep) noexcept {
    for (auto it = children_.begin(); it != children_.end();) {
        if (it->uncertain || ((it->episode == episode) != keep))
            it = eraseChild(it);
        else
            ++it;
    }
}
void Session::record(Scope& scope,
                     Child& child,
                     const rgn::IncrementalSearchReport& after) noexcept {
    // O(1) aggregates per child boundary; report never rescans its descendant
    // tree. Graph traversal, child algorithm and host/allocator costs excluded.
    const auto& before = child.cached;
    const auto same = before.episode == after.episode;
    childStates_ = childStates_ - before.search.statistics.states + after.search.statistics.states;
    childQueued_ = childQueued_ - before.search.statistics.queued + after.search.statistics.queued;
    childControl_ = childControl_ - before.search.statistics.controlBytes
                    + after.search.statistics.controlBytes;
    scope.sourceCalls +=
        after.search.statistics.sourceCalls - (same ? before.search.statistics.sourceCalls : 0);
    scope.expansions +=
        after.search.statistics.expansions - (same ? before.search.statistics.expansions : 0);
    scope.generated +=
        after.search.statistics.generated - (same ? before.search.statistics.generated : 0);
    const auto base = childPending_ - child.pendingTracked;
    if (after.pendingChangedStates > std::numeric_limits<std::size_t>::max() - base) {
        scope.fail(rgn::SearchSourceStatus::numericRange);
        child.pendingTracked = 0;
        childPending_ = base;
    } else {
        child.pendingTracked = after.pendingChangedStates;
        childPending_ = base + child.pendingTracked;
    }
    if (ownPending_ > std::numeric_limits<std::size_t>::max() - childPending_)
        scope.fail(rgn::SearchSourceStatus::numericRange);
    else
        result_.pendingChangedStates = ownPending_ + childPending_;
    child.cached = after;
    latch(scope, after.search.status);
}
DelegateReport
Session::createChild(Scope& scope, factory::TextInput input, rgn::IncrementalSearchLimits limits) {
    if (!scope.ready())
        return failed(scope);
    const auto& caps = ledger_.limits;
    if (ledger_.created >= caps.maximumQueries || depth_ >= caps.maximumDepth
        || limits.maximumStates > limits_.maximumStates - reservedStates_
        || limits.maximumQueuedEntries > limits_.maximumQueuedEntries - reservedQueued_
        || limits.maximumRetainedBytes > limits_.maximumRetainedBytes
        || limits.maximumScratchBytes > limits_.maximumScratchBytes
        || limits.maximumChangedStates > limits_.maximumChangedStates) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
        return failed(scope);
    }
    if (nextChild_ == static_cast<std::uint64_t>(std::numeric_limits<jlong>::max())) {
        scope.fail(rgn::SearchSourceStatus::numericRange);
        return failed(scope);
    }
    if (!scope.visit(sizeof(DelegateReport)) || !scope.grant.consume(1))
        return failed(scope);
    try {
        auto* call = Call::current();
        if (!call)
            throw std::logic_error("Delegation requires its owner call");
        auto key = readText(
            call->environment(), input.value, caps.maximumKeyBytes, &scope.grant, scope.wire);
        if (key.empty()) {
            scope.fail(rgn::SearchSourceStatus::invalid);
            return failed(scope);
        }
        ++ledger_.created;
        auto id = nextChild_++;
        children_.push_back(Child{id, limits, &scope.grant, scope.episode, {}});
        reservedStates_ += limits.maximumStates;
        reservedQueued_ += limits.maximumQueuedEntries;
        try {
            const NativeCall native(scope);
            const Creating frame(ledger_, depth_ + 1, *scope.steps);
            auto built = root_->repair.create(std::string_view(key.data(), key.size()),
                                              scope.graph,
                                              scope.request,
                                              limits,
                                              scope.grant,
                                              memory_);
            if (!built.session) {
                eraseChild(std::prev(children_.end()));
                scope.fail(built.status == rgn::IncrementalCreationStatus::unknownStrategy
                               ? rgn::SearchSourceStatus::unsupported
                           : built.status == rgn::IncrementalCreationStatus::allocationFailure
                               ? rgn::SearchSourceStatus::allocationFailure
                               : rgn::SearchSourceStatus::callbackFailure);
                return failed(scope);
            }
            auto& child = children_.back();
            child.value = std::move(built.session);
            record(scope, child, child.value->report());
            return {factory::OperationStatus::ready, id, child.cached, scope.grant.used()};
        } catch (...) {
            eraseChild(std::prev(children_.end()));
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
    return failed(scope);
}
DelegateReport
Session::child(Scope& scope, std::uint64_t id, std::optional<std::uint64_t> maximum, bool cancel) {
    if (!scope.ready(!maximum && !cancel))
        return failed(scope);
    auto* child = findChild(scope, id);
    if (!child)
        return failed(scope);
    if ((maximum || cancel) && child->episode != scope.episode) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return failed(scope);
    }
    if (maximum && *maximum > *scope.steps) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return failed(scope);
    }
    if (!scope.visit(sizeof(DelegateReport)) || !scope.grant.consume(1))
        return failed(scope);
    const NativeCall native(scope);
    try {
        if (maximum) {
            *scope.steps -= *maximum;
            (void)child->value->advance(*maximum);
        } else if (cancel)
            child->value->cancel();
        record(scope, *child, child->value->report());
        return {factory::operationStatus(factory::queryStatus(scope.status())),
                id,
                child->cached,
                child->grant->used()};
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    return failed(scope);
}
DelegateMutation Session::mutateChild(Scope& scope, std::uint64_t id) {
    auto refused = [&] {
        return DelegateMutation{factory::operationStatus(factory::queryStatus(scope.status())),
                                rgn::IncrementalUpdateStatus::refused,
                                factory::queryStatus(scope.status()),
                                0,
                                report(),
                                scope.grant.used()};
    };
    if (!scope.ready() || !scope.operation) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return refused();
    }
    auto* child = findChild(scope, id);
    if (!child)
        return refused();
    if (child->episode == scope.episode) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return refused();
    }
    if (!scope.visit(sizeof(DelegateMutation)) || !scope.grant.consume(1))
        return refused();
    const NativeCall native(scope);
    const auto previous = scope.irreversible;
    scope.irreversible = true;
    child->uncertain = true;
    try {
        rgn::IncrementalSearchUpdate result;
        if (*scope.operation == Operation::update)
            result = child->value->update(scope.graph, *scope.changes, scope.request, scope.grant);
        else if (*scope.operation == Operation::reanchor)
            result = child->value->reanchor(scope.request, scope.grant);
        else
            result = child->value->refresh(scope.request, scope.grant);
        child->uncertain = false;
        if (result.accepted()) {
            child->grant = &scope.grant;
            child->episode = scope.episode;
        } else
            scope.irreversible = previous;
        record(scope, *child, child->value->report());
        return {factory::operationStatus(factory::queryStatus(scope.status())),
                result.status,
                result.problem,
                result.work,
                child->cached,
                child->grant->used()};
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    return refused();
}
factory::OperationStatus Session::releaseChild(Scope& scope, std::uint64_t id) {
    if (!scope.ready())
        return factory::operationStatus(factory::queryStatus(scope.status()));
    const NativeCall native(scope);
    for (auto it = children_.begin(); it != children_.end(); ++it)
        if (it->id == id) {
            if (scope.operation && it->episode != scope.episode)
                scope.irreversible = true;
            auto failures = root_->retirementFailures;
            eraseChild(it);
            if (failures != root_->retirementFailures)
                scope.fail(rgn::SearchSourceStatus::callbackFailure);
            return factory::operationStatus(factory::queryStatus(scope.status()));
        }
    scope.fail(rgn::SearchSourceStatus::invalid);
    return factory::OperationStatus::invalid;
}
factory::OperationStatus Session::copyChild(Scope& scope,
                                            std::uint64_t id,
                                            factory::CallbackInput output,
                                            std::uint64_t expected) {
    if (!scope.ready(true))
        return factory::operationStatus(factory::queryStatus(scope.status()));
    auto* child = findChild(scope, id);
    if (!child)
        return factory::OperationStatus::invalid;
    if (child->episode != scope.episode || child->cached.search.status != rgn::SearchStatus::found
        || expected != child->cached.search.pathSize) {
        scope.fail(rgn::SearchSourceStatus::invalid);
        return factory::OperationStatus::invalid;
    }
    const NativeCall native(scope, false);
    try {
        // P steps: O(P) native staging under scratch, then bounded per-step JNI
        // emission. No partial native child copy is emitted; VM/sink work excluded.
        std::pmr::vector<rgn::SearchPathStep> path(&scope.scratch);
        path.resize(expected);
        rgn::SearchCopyStatus code;
        {
            const SuspendedQueryScope suspended(*scope.borrow);
            code = child->value->copyPath(path);
        }
        record(scope, *child, child->value->report());
        if (code != rgn::SearchCopyStatus::copied) {
            if (scope.status() == rgn::SearchSourceStatus::ready)
                scope.fail(rgn::SearchSourceStatus::invalid);
            return factory::operationStatus(factory::queryStatus(scope.status()));
        }
        for (const auto& step : path) {
            if (!scope.visit(sizeof(step)))
                break;
            bool accepted =
                definition_->dispatch.call(false, [&](JNIEnv& env, jclass type, jobject) {
                    auto value = values::copyValue(env, step);
                    auto result = env.CallStaticBooleanMethod(
                        type, definition_->methods->sink, output.value, value);
                    pending(env);
                    return result == JNI_TRUE;
                });
            if (!accepted) {
                scope.fail(Call::current() && Call::current()->failed()
                               ? rgn::SearchSourceStatus::callbackFailure
                               : rgn::SearchSourceStatus::invalid);
                break;
            }
        }
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        scope.fail(rgn::SearchSourceStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        scope.fail(rgn::SearchSourceStatus::allocationFailure);
    } catch (...) {
        scope.fail(rgn::SearchSourceStatus::callbackFailure);
    }
    return factory::operationStatus(factory::queryStatus(scope.status()));
}
DelegateReport
delegate(std::uint64_t token, factory::TextInput key, rgn::IncrementalSearchLimits limits) {
    auto& scope = Scope::find(token);
    return scope.owner.createChild(scope, key, limits);
}
DelegateReport readDelegate(std::uint64_t token, std::uint64_t id) {
    auto& scope = Scope::find(token);
    return scope.owner.child(scope, id, {}, false);
}
DelegateReport advanceDelegate(std::uint64_t token, std::uint64_t id, std::uint64_t maximum) {
    auto& scope = Scope::find(token);
    return scope.owner.child(scope, id, maximum, false);
}
DelegateReport cancelDelegate(std::uint64_t token, std::uint64_t id) {
    auto& scope = Scope::find(token);
    return scope.owner.child(scope, id, {}, true);
}
DelegateMutation mutateDelegate(std::uint64_t token, std::uint64_t id) {
    auto& scope = Scope::find(token);
    return scope.owner.mutateChild(scope, id);
}
factory::OperationStatus releaseDelegate(std::uint64_t token, std::uint64_t id) {
    auto& scope = Scope::find(token);
    return scope.owner.releaseChild(scope, id);
}
factory::OperationStatus copyDelegate(std::uint64_t token,
                                      std::uint64_t id,
                                      factory::CallbackInput output,
                                      std::uint64_t expected) {
    auto& scope = Scope::find(token);
    return scope.owner.copyChild(scope, id, output, expected);
}
}
