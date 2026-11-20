// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../support/call.h"
#include "../support/query_context.h"

namespace rgn_java::jni::mission {
template <class Value>
class ScopedInput {
public:
    ScopedInput(const Value& input, rgn::WorkContext& context)
        : query(context), value(input), previous_(active) {
        active = this;
    }
    ~ScopedInput() {
        active = previous_;
    }
    static ScopedInput* find(JNIEnv& env, jlong token) {
        const auto* scope = QueryScope::find(env, token);
        if (!scope)
            return nullptr;
        if (!active || scope != &active->query) {
            raise(env, "java/lang/IllegalStateException", "Mission callback loan has ended");
            return nullptr;
        }
        return active;
    }
    QueryScope query;
    const Value& value;

private:
    ScopedInput* previous_;
    inline static thread_local ScopedInput* active{};
};
}
