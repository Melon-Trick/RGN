// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "factory_state.h"
#include "../../../support/text.h"

namespace rgn_java::jni::navigation::factory {
template <class Install>
RegistryReport registerFactory(RegistryHandle handle,
                               TextInput input,
                               std::size_t controls,
                               std::size_t extraWireBytes,
                               Install&& install) {
    if (!handle.value)
        throw std::invalid_argument("Missing registry owner");
    const auto& root = handle.value->mutableState;
    if (!root)
        return inspect(handle);
    const auto fixed = sizeof(RegistryHandle) + sizeof(TextInput) + sizeof(CallbackInput)
                       + sizeof(RegistryReport) + extraWireBytes;
    root->wireBytes = root->limits.maximumWireBytes >= fixed ? fixed : 0;
    if (root->strategies >= root->limits.maximumStrategies || root->limits.maximumWireBytes < fixed)
        return root->report(OperationStatus::memoryLimit);
    auto* call = Call::current();
    if (!call)
        throw std::logic_error("Factory registration requires its owner call");
    rgn::QuotaResource staging(root->limits.maximumWireBytes - fixed,
                               *std::pmr::new_delete_resource());
    const auto report = [&](OperationStatus status = OperationStatus::ready) {
        root->wireBytes = fixed + staging.peak();
        return root->report(status);
    };
    try {
        auto key = readText(call->environment(),
                            input.value,
                            root->limits.maximumKeyBytes - root->keyBytes,
                            &root->setup,
                            staging);
        if (key.empty())
            return report(OperationStatus::invalid);
        const auto accepted = install(root, std::string(key.data(), key.size()));
        if (!accepted)
            return report(OperationStatus::invalid);
        ++root->strategies;
        root->keyBytes += key.size();
        root->definitionBytes += controls;
        return report();
    } catch (const TextError& error) {
        return report(error.failure == TextFailure::invalid     ? OperationStatus::invalid
                      : error.failure == TextFailure::workLimit ? OperationStatus::workLimit
                                                                : OperationStatus::memoryLimit);
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        return report(OperationStatus::memoryLimit);
    } catch (const std::bad_alloc&) {
        return report(OperationStatus::allocationFailure);
    }
}
}
