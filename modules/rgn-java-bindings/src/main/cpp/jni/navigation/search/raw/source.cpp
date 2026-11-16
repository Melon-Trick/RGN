// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "source.h"
#include "raw_values.h"
#include "raw_methods.h"
#include "../../../../navigation/field/table_wire.h"
#include <bit>
#include <cmath>
namespace rgn_java::jni::navigation::raw {
namespace {
using Status = rgn::SearchSourceStatus;
const destination::GraphWireLayout& graphWire() noexcept {
    static const auto layout = destination::tableWireLayout().graph;
    return layout;
}
class Scope {
public:
    Scope(rgn::WorkContext& parent, std::size_t cap, bool wire)
        : memory(cap, parent.memory), context{parent.work, wire ? parent.memory : memory},
          wire(wire), wireScratch_(&parent.memory), previous_(activeScope) {
        if (auto* previous = QueryScope::current())
            suspended_.emplace(*previous);
        query.emplace(context, wire ? &wireScratch_ : nullptr);
        activeScope = this;
    }
    ~Scope() {
        activeScope = previous_;
        query.reset();
        suspended_.reset();
    }
    static Scope& find(std::uint64_t token) {
        if (!activeScope || activeScope->query->token() != static_cast<jlong>(token)
            || QueryScope::current() != &*activeScope->query) {
            if (activeScope)
                activeScope->failure = Status::invalid;
            throw std::logic_error("Expired or suspended raw search sink");
        }
        return *activeScope;
    }
    Status outcome(Status value) const noexcept {
        if (context.work.exhausted())
            return Status::workLimit;
        if (failure != Status::ready)
            return failure;
        switch (query->failure()) {
            case ResourceFailure::workLimit:
                return Status::workLimit;
            case ResourceFailure::memoryLimit:
                return Status::memoryLimit;
            case ResourceFailure::allocationFailure:
                return Status::allocationFailure;
            default:
                break;
        }
        if (memory.failure() == ResourceFailure::memoryLimit)
            return Status::memoryLimit;
        if (memory.failure() == ResourceFailure::allocationFailure)
            return Status::allocationFailure;
        return value;
    }
    template <class T, class Sink>
    bool emit(const T& value, Sink* sink) {
        if (stopped_ || !sink) {
            failure = Status::invalid;
            return false;
        }
        if (outcome(Status::ready) != Status::ready)
            return false;
        const auto bytes = wire ? graphWire().arc : sizeof(T);
        if (!memory.visit(bytes) || !context.work.consume(1))
            return false;
        try {
            const SuspendedQueryScope guard(*query);
            stopped_ = !sink->offer(value);
            return !stopped_ && outcome(Status::ready) == Status::ready;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure = Status::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure = Status::allocationFailure;
        } catch (...) {
            failure = Status::callbackFailure;
        }
        return false;
    }
    factory::CallbackMemory memory;
    rgn::WorkContext context;
    std::optional<QueryScope> query;
    rgn::SearchTransitionSink* transitions{};
    rgn::SearchArcSink* arcs{};
    rgn::SearchState state{};
    rgn::SearchAdjacency direction{};
    Status failure{Status::ready};
    const bool wire;

private:
    std::pmr::monotonic_buffer_resource wireScratch_;
    std::optional<SuspendedQueryScope> suspended_;
    Scope* previous_;
    bool stopped_{};
    static thread_local Scope* activeScope;
};
thread_local Scope* Scope::activeScope{};
}
Host::Host(JNIEnv& env, jobject source, bool graph, std::size_t cap, GraphAccounting accounting)
    : dispatch_(env, source, values::callbackClass, 64), callbackBytes_(cap),
      accounting_(accounting) {
    auto expected = checked(env,
                            env.FindClass(graph ? "rgn/navigation/search/RevisableSearchGraph"
                                                : "rgn/navigation/search/SearchSpace"));
    requireInstance(env, source, expected);
    env.DeleteLocalRef(expected);
    const values::MethodIds methods(env, dispatch_);
    revision_ = graph ? methods.graphRevision : methods.spaceRevision;
    exhaustion_ = graph ? methods.graphExhaustion : methods.spaceExhaustion;
    evaluate_ = methods.evaluate;
    expand_ = methods.expand;
    presence_ = methods.presence;
    estimate_ = methods.estimate;
    arcs_ = methods.arcs;
}
rgn::SourceRevision Host::revision() const noexcept {
    auto* call = Call::current();
    const bool alreadyFailed = call && call->failed();
    auto result =
        dispatch_.call(rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject callback) {
            return values::readValue<rgn::SourceRevision>(
                env, checked(env, env.CallStaticObjectMethod(type, revision_, callback)));
        });
    // Dispatch skips after an unrelated factory failure. Do not misclassify
    // that fallback as a source-metadata failure or call the host again.
    if (!alreadyFailed && (!result.identity || !result.revision))
        invalidMetadata_ = true;
    return result;
}
Status Host::exhaustion() const noexcept {
    return dispatch_.call(Status::callbackFailure, [&](JNIEnv& env, jclass type, jobject callback) {
        return values::readValue<Status>(
            env, checked(env, env.CallStaticObjectMethod(type, exhaustion_, callback)));
    });
}
template <class Result, class Function>
Result
Host::run(rgn::WorkContext& context, std::size_t fixed, Result failure, Function&& function) {
    if (busy_) {
        failure.status = Status::invalid;
        return failure;
    }
    const bool wire = accounting_ == GraphAccounting::wire;
    if (!wire && !context.work.consume(1)) {
        failure.status = Status::workLimit;
        return failure;
    }
    busy_ = true;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    try {
        Scope scope(context, callbackBytes_, wire);
        if ((wire && !scope.memory.visit(graphWire().callback)) || !scope.memory.visit(fixed)) {
            failure.status = Status::memoryLimit;
            return failure;
        }
        // E emissions: O(E) conversions, O(1) adapter controls. Callback scratch
        // and visited bytes share one cap; upstream algorithm/VM/host costs excluded.
        auto result = dispatch_.call(failure, [&](JNIEnv& env, jclass type, jobject callback) {
            return function(env, type, callback, scope);
        });
        result.status = scope.outcome(result.status);
        return result;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        failure.status = Status::memoryLimit;
    } catch (const std::bad_alloc&) {
        failure.status = Status::allocationFailure;
    } catch (...) {
        failure.status = Status::callbackFailure;
    }
    return failure;
}
rgn::SearchEvaluation Host::evaluate(rgn::SearchState state, rgn::WorkContext& work) {
    return run(work,
               sizeof(rgn::SearchEvaluation),
               rgn::SearchEvaluation{Status::callbackFailure, false, 0},
               [&](JNIEnv& env, jclass type, jobject callback, Scope& scope) {
                   auto result = values::readValue<rgn::SearchEvaluation>(
                       env,
                       checked(env,
                               env.CallStaticObjectMethod(type,
                                                          evaluate_,
                                                          callback,
                                                          std::bit_cast<jlong>(state.value),
                                                          scope.query->token())));
                   if (result.status == Status::ready
                       && (!std::isfinite(result.heuristic) || result.heuristic < 0
                           || (result.goal && result.heuristic != 0)))
                       result.status = Status::invalid;
                   return result;
               });
}
Status
Host::expand(rgn::SearchState state, rgn::SearchTransitionSink& sink, rgn::WorkContext& work) {
    auto result =
        run(work,
            sizeof(Status),
            rgn::SearchPresence{Status::callbackFailure, false},
            [&](JNIEnv& env, jclass type, jobject callback, Scope& scope) {
                scope.transitions = &sink;
                return rgn::SearchPresence{
                    values::readValue<Status>(
                        env,
                        checked(env,
                                env.CallStaticObjectMethod(type,
                                                           expand_,
                                                           callback,
                                                           std::bit_cast<jlong>(state.value),
                                                           scope.query->token()))),
                    false};
            });
    return result.status;
}
rgn::SearchPresence Host::presence(rgn::SearchState state, rgn::WorkContext& work) {
    return run(work,
               accounting_ == GraphAccounting::wire ? graphWire().presence
                                                    : sizeof(rgn::SearchPresence),
               rgn::SearchPresence{Status::callbackFailure, false},
               [&](JNIEnv& env, jclass type, jobject callback, Scope& scope) {
                   return values::readValue<rgn::SearchPresence>(
                       env,
                       checked(env,
                               env.CallStaticObjectMethod(type,
                                                          presence_,
                                                          callback,
                                                          std::bit_cast<jlong>(state.value),
                                                          scope.query->token())));
               });
}
rgn::SearchBound
Host::estimate(rgn::SearchState from, rgn::SearchState to, rgn::WorkContext& work) {
    return run(work,
               accounting_ == GraphAccounting::wire ? graphWire().bound : sizeof(rgn::SearchBound),
               rgn::SearchBound{Status::callbackFailure, 0},
               [&](JNIEnv& env, jclass type, jobject callback, Scope& scope) {
                   auto result = values::readValue<rgn::SearchBound>(
                       env,
                       checked(env,
                               env.CallStaticObjectMethod(type,
                                                          estimate_,
                                                          callback,
                                                          std::bit_cast<jlong>(from.value),
                                                          std::bit_cast<jlong>(to.value),
                                                          scope.query->token())));
                   if (result.status == Status::ready
                       && (!std::isfinite(result.value) || result.value < 0
                           || (from == to && result.value != 0)))
                       result.status = Status::invalid;
                   return result;
               });
}
Status Host::arcs(rgn::SearchState state,
                  rgn::SearchAdjacency direction,
                  rgn::SearchArcSink& sink,
                  rgn::WorkContext& work) {
    auto result =
        run(work,
            accounting_ == GraphAccounting::wire ? graphWire().arcs : sizeof(Status),
            rgn::SearchPresence{Status::callbackFailure, false},
            [&](JNIEnv& env, jclass type, jobject callback, Scope& scope) {
                scope.arcs = &sink;
                scope.state = state;
                scope.direction = direction;
                return rgn::SearchPresence{
                    values::readValue<Status>(
                        env,
                        checked(env,
                                env.CallStaticObjectMethod(type,
                                                           arcs_,
                                                           callback,
                                                           std::bit_cast<jlong>(state.value),
                                                           values::copyValue(env, direction),
                                                           scope.query->token()))),
                    false};
            });
    return result.status;
}
bool offerTransition(std::uint64_t token, rgn::SearchTransition value) {
    auto& scope = Scope::find(token);
    if (!std::isfinite(value.cost) || value.cost < 0) {
        scope.failure = Status::invalid;
        return false;
    }
    return scope.emit(value, scope.transitions);
}
bool offerArc(std::uint64_t token, rgn::SearchArc value) {
    auto& scope = Scope::find(token);
    if (!scope.wire
        && (!std::isfinite(value.cost) || value.cost < 0
            || (scope.direction == rgn::SearchAdjacency::outgoing ? value.from != scope.state
                                                                  : value.target != scope.state))) {
        scope.failure = Status::invalid;
        return false;
    }
    return scope.emit(value, scope.arcs);
}
void failedConversion(std::uint64_t token) noexcept {
    try {
        Scope::find(token).failure = Status::callbackFailure;
    } catch (...) {}
}
}
