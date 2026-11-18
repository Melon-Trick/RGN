// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/objects.h"
#include <rgn/navigation/navigation.h>
#include <variant>
namespace rgn_java::jni::navigation::execution {
using StopProof = std::variant<rgn::NavigationStop, rgn::NavigationPartialContinuation>;
struct StopPeer {
    StopProof value;
    const rgn::NavigationStop& stop() const noexcept {
        if (const auto* continuation = std::get_if<rgn::NavigationPartialContinuation>(&value))
            return continuation->stop();
        return std::get<rgn::NavigationStop>(value);
    }
};
jobject captureStop(JNIEnv&, std::optional<StopProof>, std::size_t);
}
