// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "context.h"
#include "source.h"
#include "../search/registry.h"
#include "../../movement/catalogue/catalogue.h"
#include "../../movement/values.h"
#include "../../support/callback_dispatch.h"
#include "../../support/query_context.h"
#include "rgn_internal_jni_navigation_context_NativeContext.h"
#include "rgn_internal_jni_navigation_context_NativeSourceCallbacks.h"
#include <rgn/navigation/configuration.h>
#include <rgn/planning/regional_movement.h>
#include <rgn/support/quota_resource.h>
#include <bit>
#include <cmath>

namespace rgn_java::jni::navigation {
std::optional<rgn::NavigationSourceDomain> readSourceDomain(JNIEnv& env, jobject value) {
    constexpr auto type = "rgn/navigation/context/NavigationSourceComposition$Domain";
    constexpr auto signature = "Lrgn/navigation/context/NavigationSourceComposition$Domain;";
    if (enumMatches(env, value, type, "GROUND", signature))
        return rgn::NavigationSourceDomain::ground;
    if (enumMatches(env, value, type, "VOLUME", signature))
        return rgn::NavigationSourceDomain::volume;
    return {};
}

namespace {
using Status = rgn::SearchSourceStatus;
bool finite(const rgn::MovementState& state) noexcept {
    return state.position.finite() && state.velocity.finite();
}
rgn::MovementLookup transition(JNIEnv& env,
                               jobject input,
                               const rgn::MovementCatalogue& catalogue,
                               const rgn::NavigationConfiguration* selection,
                               rgn::WorkBudget& work) {
    const auto type =
        checked(env, env.FindClass("rgn/navigation/source/MovementSource$Transition"));
    requireInstance(env, input, type);
    env.DeleteLocalRef(type);
    Record value(env, input);
    const auto model = value.wide("model");
    const auto entries = catalogue.entries();
    if (model < 0 || static_cast<std::uint64_t>(model) >= entries.size())
        return {Status::invalid, {}};
    const auto request =
        movement::readRequest(env, value.object("request", "Lrgn/movement/MovementModel$Request;"));
    if (!finite(request.initial) || !finite(request.terminal))
        return {Status::invalid, {}};
    // O(1) index and shared model pin for unprofiled sources. A selected
    // source uses the bounded native lookup (O(M*K) for M entries and K bytes)
    // and O(D) duration checks. Neither path retains an edge, key or model copy.
    const auto* entry = entries[static_cast<std::size_t>(model)].get();
    if (selection) {
        const auto choice = selection->findMovement(entry->key(), work);
        if (!choice.entry)
            return {choice.status, {}};
        if (choice.entry->modelRevision() != entry->modelRevision())
            return {Status::stale, {}};
        entry = choice.entry;
        if (!work.consume(1))
            return {Status::workLimit, {}};
        const auto distance = (request.terminal.position - request.initial.position).length();
        if (!std::isfinite(distance))
            return {Status::numericRange, {}};
        if (distance > entry->choice().maximumDistance)
            return {Status::unsupported, {}};
        const auto admitted = rgn::checkRegionalMovementDuration(*entry, request.duration, work);
        if (admitted != Status::ready)
            return {admitted, {}};
    }
    return {Status::ready,
            rgn::MovementTransition{{std::bit_cast<std::uint64_t>(value.wide("from"))},
                                    {std::bit_cast<std::uint64_t>(value.wide("target"))},
                                    {std::bit_cast<std::uint64_t>(value.wide("action"))},
                                    entry->choice().model,
                                    request}};
}
class SourceScope {
public:
    SourceScope(rgn::WorkContext& context,
                const rgn::MovementCatalogue& models,
                const rgn::NavigationConfiguration* selection,
                std::size_t cap,
                rgn::MovementTransitionSink* sink)
        : query(context), models_(models), selection_(selection), cap_(cap), sink_(sink),
          previous_(active) {
        active = this;
    }
    ~SourceScope() {
        active = previous_;
    }
    static SourceScope* find(JNIEnv& env, jlong token) {
        // The parent token is deliberately suspended during downstream physics.
        // Refuse recursive emission BEFORE token resolution and latch its fault.
        if (active && active->query.token() == token && active->offering_) {
            active->failure_ = Status::invalid;
            const auto refused = construct(env,
                                           "rgn/navigation/search/SearchQuery$SearchException",
                                           "(Lrgn/support/Status;)V",
                                           status(env, "REENTRANT"));
            env.Throw(static_cast<jthrowable>(refused));
            return nullptr;
        }
        const auto* query = QueryScope::find(env, token);
        if (!query)
            return nullptr;
        if (!active || query != &active->query || !active->sink_) {
            raise(env, "java/lang/IllegalStateException", "Inactive physical source sink");
            return nullptr;
        }
        return active;
    }
    bool charge(std::size_t bytes) noexcept {
        if (failure_ != Status::ready)
            return false;
        if (bytes > cap_ - used_) {
            failure_ = Status::memoryLimit;
            return false;
        }
        used_ += bytes;
        return true;
    }
    rgn::MovementLookup decode(JNIEnv& env, jobject value) const {
        return transition(env, value, models_, selection_, query.context().work);
    }
    bool offer(JNIEnv& env, jobject value) {
        if (stopped_ || outcome(Status::ready) != Status::ready)
            return false;
        if (!query.context().work.consume(1) || !charge(sizeof(rgn::MovementTransition)))
            return false;
        const auto proposal = decode(env, value);
        if (proposal.status != Status::ready) {
            failure_ = proposal.status;
            return false;
        }
        offering_ = true;
        struct Leave {
            bool& value;
            ~Leave() {
                value = false;
            }
        } leave{offering_};
        // The downstream native validator owns its scope on the SAME grant and
        // upstream resource. Parent allocations survive; token-based context
        // access is suspended. No new source call or budget renewal is allowed.
        SuspendedQueryScope suspended(query);
        try {
            const bool accepted = sink_->offer(*proposal.transition);
            stopped_ = !accepted || outcome(Status::ready) != Status::ready;
            return !stopped_;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            failure_ = Status::memoryLimit;
        } catch (const std::bad_alloc&) {
            failure_ = Status::allocationFailure;
        } catch (...) {
            failure_ = Status::callbackFailure;
        }
        return false;
    }
    Status outcome(Status result) const noexcept {
        switch (query.failure()) {
            case ResourceFailure::workLimit:
                return Status::workLimit;
            case ResourceFailure::memoryLimit:
                return Status::memoryLimit;
            case ResourceFailure::allocationFailure:
                return Status::allocationFailure;
            case ResourceFailure::none:
                break;
        }
        // The actual native downstream sink owns the reason for false (including
        // state/work refusals). Do not invent a source error for its ordinary stop.
        return failure_ != Status::ready ? failure_ : result;
    }
    QueryScope query;

private:
    const rgn::MovementCatalogue& models_;
    const rgn::NavigationConfiguration* selection_;
    std::size_t cap_, used_{};
    rgn::MovementTransitionSink* sink_;
    SourceScope* previous_;
    Status failure_{Status::ready};
    bool stopped_{}, offering_{};
    static thread_local SourceScope* active;
};
thread_local SourceScope* SourceScope::active{};
class Source : public rgn::MovementSource {
public:
    Source(JNIEnv& env,
           jobject callback,
           rgn::MovementCatalogue catalogue,
           std::size_t scratch,
           std::size_t callbackBytes)
        : dispatch_(
              env, callback, "rgn/internal/jni/navigation/context/NativeSourceCallbacks", 128),
          catalogue_(std::move(catalogue)), scratch_(scratch), callbackBytes_(callbackBytes) {
        revision_ = dispatch_.method(
            env, "revision", "(Lrgn/navigation/source/MovementSource;)Lrgn/support/Revision;");
        exhaustion_ = dispatch_.method(
            env,
            "exhaustion",
            "(Lrgn/navigation/source/MovementSource;)Lrgn/navigation/search/SearchSpace$Availability;");
        state_ = dispatch_.method(
            env,
            "state",
            "(Lrgn/navigation/source/MovementSource;JJ)Lrgn/navigation/source/MovementSource$Node;");
        describe_ = dispatch_.method(
            env,
            "describe",
            "(Lrgn/navigation/source/MovementSource;JJ)Lrgn/navigation/source/MovementSource$Lookup;");
        presence_ = dispatch_.method(
            env,
            "presence",
            "(Lrgn/navigation/source/MovementSource;JJ)Lrgn/navigation/source/MovementSource$Presence;");
        enumerate_ = dispatch_.method(
            env,
            "enumerate",
            "(Lrgn/navigation/source/MovementSource;JZJ)Lrgn/navigation/search/SearchSpace$Availability;");
    }
    rgn::SourceRevision revision() const noexcept override {
        // An earlier operation's cause disables dispatch. Its fallback is NOT
        // evidence of a failed metadata read; do not poison a healthy snapshot.
        if (!Call::current() || Call::current()->failed())
            return {};
        if (metadataFault_ != Status::ready) {
            restoreCause();
            return {};
        }
        const auto value =
            dispatch_.call(rgn::SourceRevision{}, [&](JNIEnv& env, jclass type, jobject callback) {
                const auto result = env.CallStaticObjectMethod(type, revision_, callback);
                pending(env);
                return movement::readRevision(env, result);
            });
        if (auto* call = Call::current(); call && call->failed()) {
            metadataFault_ = Status::callbackFailure;
            // Fatal metadata belongs to this immutable source snapshot, not to
            // each consumer. Pin its first cause once, using common RAII storage.
            if (call->cause()) {
                try {
                    metadataCause_.emplace(call->environment(), call->cause());
                } catch (...) {} // The existing Call still owns the original fault.
            }
        } else if (!value.identity || !value.revision) {
            metadataFault_ = Status::invalid;
        }
        return metadataFault_ == Status::ready ? value : rgn::SourceRevision{};
    }
    Status exhaustionStatus() const noexcept override {
        if (metadataFault_ != Status::ready) {
            restoreCause();
            return metadataFault_;
        }
        return dispatch_.call(
            Status::callbackFailure, [&](JNIEnv& env, jclass type, jobject callback) {
                const auto result = env.CallStaticObjectMethod(type, exhaustion_, callback);
                pending(env);
                return readAvailability(env, result);
            });
    }
    rgn::MovementNodeResult state(rgn::SearchState id, rgn::WorkContext& context) override {
        rgn::MovementNodeResult result{Status::invalid, {}};
        result.status = run(
            context,
            sizeof(result),
            nullptr,
            [&](JNIEnv& env, jclass type, jobject callback, SourceScope& scope) {
                const auto value = env.CallStaticObjectMethod(
                    type, state_, callback, std::bit_cast<jlong>(id.value), scope.query.token());
                pending(env);
                Record output(env, value);
                const auto status = readAvailability(
                    env,
                    output.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
                const auto state =
                    optionalValue(env, output.object("state", "Ljava/util/Optional;"));
                if (status != Status::ready)
                    return state ? Status::invalid : status;
                if (state) {
                    const auto type = checked(env, env.FindClass("rgn/movement/State"));
                    requireInstance(env, state, type);
                    env.DeleteLocalRef(type);
                    result.state = movement::readState(env, state);
                    if (!finite(*result.state))
                        return Status::invalid;
                }
                return status;
            });
        if (result.status != Status::ready)
            result.state.reset();
        return result;
    }
    rgn::MovementLookup describe(rgn::SearchAction action, rgn::WorkContext& context) override {
        rgn::MovementLookup result{Status::invalid, {}};
        result.status = run(
            context,
            sizeof(result),
            nullptr,
            [&](JNIEnv& env, jclass type, jobject callback, SourceScope& scope) {
                const auto value = env.CallStaticObjectMethod(type,
                                                              describe_,
                                                              callback,
                                                              std::bit_cast<jlong>(action.value),
                                                              scope.query.token());
                pending(env);
                Record output(env, value);
                const auto status = readAvailability(
                    env,
                    output.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
                const auto proposal =
                    optionalValue(env, output.object("transition", "Ljava/util/Optional;"));
                if (status != Status::ready)
                    return proposal ? Status::invalid : status;
                if (proposal) {
                    auto decoded = scope.decode(env, proposal);
                    result.transition = std::move(decoded.transition);
                    return decoded.status;
                }
                return status;
            });
        if (result.status != Status::ready)
            result.transition.reset();
        return result;
    }
    Status expand(rgn::SearchState id,
                  rgn::MovementTransitionSink& sink,
                  rgn::WorkContext& context) override {
        return enumerate(id, sink, context, false);
    }
    Status incoming(rgn::SearchState id,
                    rgn::MovementTransitionSink& sink,
                    rgn::WorkContext& context) override {
        return enumerate(id, sink, context, true);
    }
    rgn::SearchPresence presence(rgn::SearchState id, rgn::WorkContext& context) override {
        rgn::SearchPresence result{Status::invalid, false};
        result.status = run(
            context,
            sizeof(result),
            nullptr,
            [&](JNIEnv& env, jclass type, jobject callback, SourceScope& scope) {
                const auto value = env.CallStaticObjectMethod(
                    type, presence_, callback, std::bit_cast<jlong>(id.value), scope.query.token());
                pending(env);
                Record output(env, value);
                const auto status = readAvailability(
                    env,
                    output.object("status", "Lrgn/navigation/search/SearchSpace$Availability;"));
                result.present = output.flag("present");
                return status != Status::ready && result.present ? Status::invalid : status;
            });
        if (result.status != Status::ready)
            result.present = false;
        return result;
    }

private:
    virtual const rgn::NavigationConfiguration* selection() const noexcept {
        return nullptr;
    }
    void restoreCause() const noexcept {
        if (metadataCause_)
            dispatch_.call(false, [&](JNIEnv& env, jclass, jobject) {
                env.Throw(static_cast<jthrowable>(metadataCause_->get()));
                pending(env);
                return false;
            });
    }
    template <class Operation>
    Status run(rgn::WorkContext& context,
               std::size_t fixedBytes,
               rgn::MovementTransitionSink* sink,
               Operation&& operation) {
        if (metadataFault_ != Status::ready) {
            restoreCause();
            return metadataFault_;
        }
        if (busy_)
            return Status::invalid;
        if (!context.work.consume(1))
            return Status::workLimit;
        busy_ = true;
        struct Leave {
            bool& value;
            ~Leave() {
                value = false;
            }
        } leave{busy_};
        rgn::QuotaResource memory(scratch_, context.memory);
        rgn::WorkContext local{context.work, memory};
        SourceScope scope(local, catalogue_, selection(), callbackBytes_, sink);
        if (!scope.charge(fixedBytes))
            return Status::memoryLimit;
        // O(1) retained descriptors/refs; O(E) conversion for E emitted transitions.
        // Scope scratch is reclaimed once, logical visited bytes latch at its cap.
        // Native search/physics and VM/host/catalogue/allocator costs are separate.
        const auto result = dispatch_.call(Status::callbackFailure,
                                           [&](JNIEnv& env, jclass type, jobject callback) {
                                               return operation(env, type, callback, scope);
                                           });
        return scope.outcome(result);
    }
    Status enumerate(rgn::SearchState id,
                     rgn::MovementTransitionSink& sink,
                     rgn::WorkContext& context,
                     bool incoming) {
        return run(context,
                   sizeof(Status),
                   &sink,
                   [&](JNIEnv& env, jclass type, jobject callback, SourceScope& scope) {
                       const auto value =
                           env.CallStaticObjectMethod(type,
                                                      enumerate_,
                                                      callback,
                                                      std::bit_cast<jlong>(id.value),
                                                      static_cast<jboolean>(incoming),
                                                      scope.query.token());
                       pending(env);
                       return readAvailability(env, value);
                   });
    }
    CallbackDispatch dispatch_;
    rgn::MovementCatalogue catalogue_;
    std::size_t scratch_, callbackBytes_;
    jmethodID revision_{}, exhaustion_{}, state_{}, describe_{}, presence_{}, enumerate_{};
    mutable Status metadataFault_{Status::ready};
    mutable std::optional<GlobalReference> metadataCause_;
    bool busy_{};
};

// The optional capability has fixed O(1) storage and shares the resolved
// table. Ordinary source allocations keep their original size; both variants
// dispatch through the same callback and quota code.
class ProfiledSource final : public Source {
public:
    ProfiledSource(JNIEnv& env,
                   jobject callback,
                   rgn::MovementCatalogue catalogue,
                   std::size_t scratch,
                   std::size_t callbackBytes,
                   const rgn::NavigationConfiguration& selection)
        : Source(env, callback, std::move(catalogue), scratch, callbackBytes),
          selection_(selection) {}

private:
    const rgn::NavigationConfiguration* selection() const noexcept override {
        return &selection_;
    }
    const rgn::NavigationConfiguration selection_;
};
}
std::size_t movementSourceControlBytes() noexcept {
    return sizeof(Source);
}
std::shared_ptr<rgn::MovementSource>
captureMovementSource(JNIEnv& env,
                      jobject callback,
                      rgn::MovementCatalogue catalogue,
                      std::size_t scratchBytes,
                      std::size_t callbackBytes,
                      std::pmr::memory_resource& memory,
                      const rgn::NavigationConfiguration* selection) {
    if (selection)
        return std::allocate_shared<ProfiledSource>(
            std::pmr::polymorphic_allocator<ProfiledSource>(&memory),
            env,
            callback,
            std::move(catalogue),
            scratchBytes,
            callbackBytes,
            *selection);
    return std::allocate_shared<Source>(std::pmr::polymorphic_allocator<Source>(&memory),
                                        env,
                                        callback,
                                        std::move(catalogue),
                                        scratchBytes,
                                        callbackBytes);
}
}
using namespace rgn_java::jni;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_context_NativeContext_sourceControlsValue(JNIEnv* env, jclass) {
    return invokeValue<jobject>(*env, [&] {
        return construct(*env,
                         "rgn/internal/jni/navigation/context/NativeContext$SourceControls",
                         "(JJJJJJ)V",
                         static_cast<jlong>(sizeof(navigation::Source)),
                         static_cast<jlong>(sizeof(rgn::MovementNodeResult)),
                         static_cast<jlong>(sizeof(rgn::MovementLookup)),
                         static_cast<jlong>(sizeof(rgn::SearchPresence)),
                         static_cast<jlong>(sizeof(rgn::SearchSourceStatus)),
                         static_cast<jlong>(sizeof(rgn::MovementTransition)));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_navigation_context_NativeContext_sourceValue(
    JNIEnv* env, jclass, jobject setup, jobject registries, jobject limits) {
    return invoke<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        Record bounded(*env, limits), configured(*env, setup);
        Record controls(
            *env,
            configured.object("limits",
                              "Lrgn/internal/jni/navigation/context/NativeContext$SourceLimits;"));
        if (navigation::size(bounded.wide("maximumHandleBytes")) < sizeof(navigation::ContextPeer)
            || navigation::size(controls.wide("maximumControlBytes")) < sizeof(navigation::Source))
            return navigation::buildContext(*env, {rgn::NavigationIssue::memoryLimit}, 0, 0, {});
        const auto models =
            readPeer<movement::catalogue::Peer>(
                *env,
                configured.object("models",
                                  "Lrgn/internal/jni/movement/catalogue/NativeCatalogue;"),
                "rgn/internal/jni/movement/catalogue/NativeCatalogue")
                .value;
        auto selected = navigation::readRegistries(*env, registries);
        rgn::WorkBudget work(navigation::size(bounded.wide("work")));
        if (!work.consume(1))
            return navigation::buildContext(
                *env, {rgn::NavigationIssue::workLimit}, work.used(), 0, {});
        const auto registryBytes = navigation::completeRegistrySelection(selected);
        auto source = navigation::captureMovementSource(
            *env,
            configured.object("topology", "Lrgn/navigation/source/MovementSource;"),
            models,
            navigation::size(controls.wide("maximumScratchBytes")),
            navigation::size(controls.wide("maximumCallbackBytes")));
        rgn::NavigationBuilder builder;
        builder
            .source(std::move(source),
                    {std::bit_cast<std::uint64_t>(configured.wide("initial"))},
                    {std::bit_cast<std::uint64_t>(configured.wide("terminal"))})
            .search(selected.search)
            .repair(selected.repair);
        auto captured = builder.capture(
            navigation::captureLimits(bounded), work, *std::pmr::new_delete_resource());
        return navigation::buildContext(*env,
                                        captured.problem,
                                        work.used(),
                                        0,
                                        captured.statistics,
                                        std::move(captured.context),
                                        sizeof(navigation::Source),
                                        registryBytes);
    });
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_navigation_context_NativeSourceCallbacks_offer(
    JNIEnv* env, jclass, jlong token, jobject value) {
    return invokeValue<jboolean>(*env, [&] {
        auto* scope = navigation::SourceScope::find(*env, token);
        return static_cast<jboolean>(scope && scope->offer(*env, value));
    });
}
