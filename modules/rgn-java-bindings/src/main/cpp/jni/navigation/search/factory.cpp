// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "factory.h"
#include "detail/query.h"
#include "detail/registration.h"
#include "../../support/text.h"
#include "factory_methods.h"
#include <limits>

namespace rgn_java::jni::navigation::factory {
void raiseScopeRefusal() {
    auto* call = Call::current();
    if (!call)
        throw std::logic_error("Search callback scope is not active");
    auto& env = call->environment();
    const auto code = status(env, "INVALID");
    const auto refusal = construct(
        env, "rgn/navigation/search/SearchQuery$SearchException", "(Lrgn/support/Status;)V", code);
    env.Throw(static_cast<jthrowable>(refusal));
    throw JavaException{};
}
rgn::SearchStatus queryStatus(OperationStatus status) noexcept {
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
        case missingData:
            return rgn::SearchStatus::missingData;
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
        case missingData:
            return OperationStatus::missingData;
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
RegistryState::RegistryState(JNIEnv& env,
                             RegistryLimits input,
                             DelegationLimits delegated,
                             jobject lifetime)
    : limits(input), delegation(delegated), setup(input.work), life(env, lifetime),
      retireMethod(values::retirementMethod(env, lifetime)), wireBytes(controls().createWireBytes) {
}
RegistryState::~RegistryState() = default;
void RegistryState::retire(jobject lease, Retirement role) noexcept {
    auto* call = Call::current();
    if (!call) {
        if (retirementFailures != static_cast<std::uint64_t>(std::numeric_limits<jlong>::max()))
            ++retirementFailures;
        return;
    }
    auto& env = call->environment();
    // Mandatory typed retirement, not another algorithm dispatch. Keep a pending
    // first exception as a LOCAL in the current owner frame: O(1) refs/storage,
    // no exception allocation/retry while unwinding. State.close errors are
    // contained in the existing Java lifecycle diagnostic. VM work is excluded.
    auto original = env.ExceptionOccurred();
    if (original)
        env.ExceptionClear();
    const auto retired = env.CallBooleanMethod(life.get(), retireMethod, lease);
    const bool unexpected = env.ExceptionCheck();
    if (unexpected)
        env.ExceptionClear();
    // Static cleanup already reports State.close errors through its Java
    // lifecycle. Repair also reports them to its native owner: explicit child
    // release uses this result without throwing after freeing the peer.
    if ((unexpected || (role == Retirement::repair && retired != JNI_TRUE))
        && retirementFailures != static_cast<std::uint64_t>(std::numeric_limits<jlong>::max()))
        ++retirementFailures;
    if (original) {
        env.Throw(original);
        env.DeleteLocalRef(original);
    }
}
RegistryReport RegistryState::report(OperationStatus status) const noexcept {
    return {status,
            strategies,
            keyBytes,
            setup.used(),
            sizeof(RegistryPeer) + sizeof(RegistryState) + definitionBytes,
            liveQueries,
            retirementFailures,
            wireBytes};
}
RegistryControls controls() noexcept {
    return {sizeof(RegistryPeer),
            sizeof(RegistryState),
            sizeof(RegistryLimits) + sizeof(DelegationLimits) + sizeof(RegistryBuild),
            sizeof(RegistryHandle) + sizeof(RegistryReport)};
}
RegistryBuild create(RegistryLimits input,
                     DelegationLimits delegated,
                     CallbackInput life,
                     std::size_t maximumHandleBytes) {
    const auto handleBytes = sizeof(RegistryPeer), stateBytes = sizeof(RegistryState);
    const auto wire =
        input.maximumWireBytes >= controls().createWireBytes ? controls().createWireBytes : 0;
    const auto refused = [&](OperationStatus status) {
        return RegistryBuild{status, handleBytes, stateBytes, {}, 0, wire};
    };
    if (input.maximumLiveQueries < 0)
        return refused(OperationStatus::invalid);
    if (input.maximumWireBytes
        < sizeof(RegistryLimits) + sizeof(DelegationLimits) + sizeof(RegistryBuild))
        return refused(OperationStatus::memoryLimit);
    if (maximumHandleBytes < handleBytes || maximumHandleBytes - handleBytes < stateBytes)
        return refused(OperationStatus::memoryLimit);
    if (!input.work)
        return refused(OperationStatus::workLimit);
    auto* call = Call::current();
    if (!call)
        throw std::logic_error("Factory registry requires its owner call");
    auto& env = call->environment();
    auto type = checked(env, env.FindClass("rgn/internal/jni/navigation/search/FactoryLifecycle"));
    requireInstance(env, life.value, type);
    env.DeleteLocalRef(type);
    auto state = std::make_shared<RegistryState>(env, input, delegated, life.value);
    (void)state->setup.consume(1);
    const auto used = state->setup.used();
    return {OperationStatus::ready, handleBytes, stateBytes, std::move(state), used, wire};
}
std::unique_ptr<RegistryPeer> makeRegistryPeer(const std::shared_ptr<RegistryState>& state) {
    return std::make_unique<RegistryPeer>(
        RegistryPeer{{state, &state->registry}, {state, &state->repair}, state});
}
jobject lifecycle(const std::shared_ptr<RegistryState>& state) noexcept {
    return state->life.get();
}
RegistryReport inspect(RegistryHandle handle) {
    if (!handle.value)
        throw std::invalid_argument("Missing registry owner");
    if (!handle.value->mutableState)
        return {OperationStatus::unsupported, 0, 0, 0, sizeof(RegistryPeer), 0, 0};
    const auto& peer = *handle.value;
    const auto& state = peer.mutableState;
    state->wireBytes = controls().reportWireBytes;
    auto result = state->report();
    // Two fixed alias fields and the state root: O(1) time/temporary storage,
    // no allocation or new shared_ptr. Count owner identity, not pointee identity.
    // Exact only under the binding's owner-thread confinement and callback guard;
    // use_count is NOT synchronization for concurrent native readers/workers.
    long localReferences = 1;
    localReferences += !state.owner_before(peer.search) && !peer.search.owner_before(state);
    localReferences += !state.owner_before(peer.repair) && !peer.repair.owner_before(state);
    result.captured = state.use_count() > localReferences;
    return result;
}
RegistryReport add(RegistryHandle handle, TextInput input, CallbackInput algorithm) {
    return registerFactory(
        handle, input, Definition::controlBytes(), 0, [&](const auto& root, std::string key) {
            auto definition =
                std::make_shared<Definition>(Call::current()->environment(), algorithm.value);
            std::weak_ptr<RegistryState> weak = root;
            return root->registry.add(
                std::move(key),
                [weak,
                 definition](auto& source, auto initial, auto& work, auto limits, auto& upstream)
                    -> std::unique_ptr<rgn::SearchQuery> {
                    auto captured = weak.lock();
                    if (!captured)
                        return {};
                    return std::make_unique<Query>(
                        std::move(captured), definition, source, initial, work, limits, upstream);
                });
        });
}

}
