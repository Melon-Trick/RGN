// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "factory_state.h"
#include "../../../support/text.h"

namespace rgn_java::jni::navigation::factory {
template <class Install>
RegistryReport
registerFactory(RegistryHandle handle, TextInput input, std::size_t controls, Install&& install) {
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
        const auto accepted = install(root, std::string(key.data(), key.size()));
        if (!accepted)
            return root->report(OperationStatus::invalid);
        ++root->strategies;
        root->keyBytes += key.size();
        root->definitionBytes += controls;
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
