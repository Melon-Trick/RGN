// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "values.h"
#include <memory>

namespace rgn_java::jni::steering {
struct RegistryState {
    RegistryState(std::size_t entries,
                  std::size_t keys,
                  std::size_t bytes,
                  std::size_t conversion,
                  std::size_t callback,
                  std::uint64_t credits)
        : maximumEntries(entries), maximumKeys(keys), maximumBytes(bytes),
          maximumConversion(conversion), maximumCallback(callback), work(credits) {}
    const std::size_t maximumEntries, maximumKeys, maximumBytes, maximumConversion, maximumCallback;
    std::size_t entries{}, keys{}, bytes{};
    rgn::WorkBudget work;
    rgn::SteeringRegistry value;
};
struct RegistryPeer {
    std::shared_ptr<RegistryState> state;
};
struct Functions {
    rgn::SteeringFunction calculate;
    rgn::SteeringValidation validate;
};
Functions callbacks(JNIEnv&, jobject, jobject, std::size_t maximumBytes);
std::size_t callbackControlBytes() noexcept;
std::size_t registryEntryBytes() noexcept;
}
