// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <optional>
#include <utility>

namespace rgn_java::jni::mission {
template <class Poll>
class ActionDelivery {
public:
    template <class Produce, class Marshal>
    jobject next(Produce&& produce, Marshal&& marshal) {
        // O(1) retained value and no extra attempt or credit on an explicit
        // request following JNI publication failure. VM conversion is separate.
        if (!pending_) {
            auto result = produce();
            if (!result.order)
                return marshal(result);
            pending_ = std::move(result);
        }
        const auto value = marshal(*pending_);
        pending_.reset();
        return value;
    }

    bool awaitingOrder() const noexcept {
        return pending_.has_value();
    }

private:
    std::optional<Poll> pending_;
};
}
