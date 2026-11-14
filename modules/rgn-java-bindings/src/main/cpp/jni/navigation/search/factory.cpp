// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "factory.h"
#include "detail/query.h"
#include "../../support/text.h"
#include "factory_methods.h"
#include <limits>

namespace rgn_java::jni::navigation::factory {
RegistryState::RegistryState(JNIEnv& env,
                             RegistryLimits input,
                             DelegationLimits delegated,
                             jobject lifetime)
    : limits(input), delegation(delegated), setup(input.work), life(env, lifetime),
      retireMethod(values::retirementMethod(env, lifetime)) {}
RegistryState::~RegistryState() = default;
void RegistryState::retire(jobject lease) noexcept {
    auto* call = Call::current();
    if (!call) {
        if (retirementFailures != std::numeric_limits<std::uint64_t>::max())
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
    (void)env.CallBooleanMethod(life.get(), retireMethod, lease);
    if (env.ExceptionCheck()) {
        env.ExceptionClear();
        if (retirementFailures != std::numeric_limits<std::uint64_t>::max())
            ++retirementFailures;
    }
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
            retirementFailures};
}
RegistryBuild create(RegistryLimits input,
                     DelegationLimits delegated,
                     CallbackInput life,
                     std::size_t maximumHandleBytes) {
    const auto handleBytes = sizeof(RegistryPeer), controls = sizeof(RegistryState);
    const auto refused = [&](OperationStatus status) {
        return RegistryBuild{status, handleBytes, controls, {}};
    };
    if (input.maximumLiveQueries < 0)
        return refused(OperationStatus::invalid);
    if (input.maximumWireBytes
        < sizeof(RegistryLimits) + sizeof(DelegationLimits) + sizeof(RegistryBuild))
        return refused(OperationStatus::memoryLimit);
    if (maximumHandleBytes < handleBytes || maximumHandleBytes - handleBytes < controls)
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
    return {OperationStatus::ready, handleBytes, controls, std::move(state)};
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
    return handle.value->mutableState->report();
}
RegistryReport add(RegistryHandle handle, TextInput input, CallbackInput algorithm) {
    if (!handle.value)
        throw std::invalid_argument("Missing registry owner");
    const auto root = handle.value->mutableState;
    if (!root)
        return inspect(handle);
    if (root->strategies >= root->limits.maximumStrategies)
        return root->report(OperationStatus::memoryLimit);
    if (root->limits.maximumWireBytes < sizeof(RegistryReport))
        return root->report(OperationStatus::memoryLimit);
    auto* call = Call::current();
    if (!call)
        throw std::logic_error("Factory registration requires its owner call");
    try {
        rgn::QuotaResource staging(root->limits.maximumWireBytes - sizeof(RegistryReport),
                                   *std::pmr::new_delete_resource());
        auto key = readText(call->environment(),
                            input.value,
                            root->limits.maximumKeyBytes - root->keyBytes,
                            &root->setup,
                            staging);
        if (key.empty())
            return root->report(OperationStatus::invalid);
        auto definition = std::make_shared<Definition>(call->environment(), algorithm.value);
        std::weak_ptr<RegistryState> weak = root;
        // The map owns definitions, never itself. Queries/captured contexts keep
        // the strong registry owner. O(S) definitions/key bytes bounded by public
        // setup caps; map/string/shared_ptr/VM allocator metadata is separate.
        const auto accepted = root->registry.add(
            std::string(key.data(), key.size()),
            [weak, definition](auto& source, auto initial, auto& work, auto limits, auto& upstream)
                -> std::unique_ptr<rgn::SearchQuery> {
                auto captured = weak.lock();
                if (!captured)
                    return {};
                return std::make_unique<Query>(
                    std::move(captured), definition, source, initial, work, limits, upstream);
            });
        if (!accepted)
            return root->report(OperationStatus::invalid);
        ++root->strategies;
        root->keyBytes += key.size();
        root->definitionBytes += Definition::controlBytes();
        return root->report();
    } catch (const TextError& error) {
        return root->report(error.failure == TextFailure::invalid ? OperationStatus::invalid
                            : error.failure == TextFailure::workLimit
                                ? OperationStatus::workLimit
                                : OperationStatus::memoryLimit);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return root->report(OperationStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        return root->report(OperationStatus::allocationFailure);
    }
}
}
