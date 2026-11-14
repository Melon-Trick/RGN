// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session.h"
#include "../detail/registration.h"

namespace rgn_java::jni::navigation::incremental {
factory::RegistryReport add(factory::RegistryHandle handle,
                            factory::TextInput key,
                            factory::CallbackInput algorithm,
                            Capabilities capabilities) {
    return factory::registerFactory(
        handle,
        key,
        Definition::controlBytes(),
        sizeof(capabilities),
        [&](const auto& root, std::string name) {
            auto definition = std::make_shared<Definition>(
                Call::current()->environment(), algorithm.value, capabilities);
            std::weak_ptr<factory::RegistryState> weak = root;
            return root->repair.add(
                std::move(name),
                [weak, definition](auto graph, auto request, auto limits, auto& work, auto& memory)
                    -> std::unique_ptr<rgn::IncrementalSearchSession> {
                    auto captured = weak.lock();
                    if (!captured)
                        return {};
                    return std::make_unique<Session>(std::move(captured),
                                                     definition,
                                                     std::move(graph),
                                                     request,
                                                     limits,
                                                     work,
                                                     memory);
                });
        });
}
}
