// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <atomic>
#include <cstdint>
#include <limits>
#include <memory>

namespace rgn_c {
class CallbackScope final {
public:
    // An unaddressable scope guards callbacks that only retire a host state.
    CallbackScope() noexcept {
        activeScope = this;
    }
    template <class Context>
    explicit CallbackScope(Context& context) noexcept
        : context_(&context), kind_(&kind<Context>), token_(nextToken()) {
        activeScope = this;
    }
    ~CallbackScope() {
        activeScope = previous_;
    }
    CallbackScope(const CallbackScope&) = delete;
    CallbackScope& operator=(const CallbackScope&) = delete;

    [[nodiscard]] std::uint64_t token() const noexcept {
        return token_;
    }
    [[nodiscard]] static bool active() noexcept {
        return activeScope != nullptr;
    }
    template <class Context>
    [[nodiscard]] static Context* find(std::uint64_t token) noexcept {
        const auto* scope = activeScope;
        if (!scope || token == 0 || token != scope->token_ || scope->kind_ != &kind<Context>)
            return nullptr;
        return static_cast<Context*>(scope->context_);
    }

private:
    static std::uint64_t nextToken() noexcept {
        // One monotonically increasing identity per scope, independent of
        // the callback family. O(1) lookup and stack space without a registry.
        // Racing owners may retry the CAS; no ID is recycled on exhaustion.
        auto token = nextScope.load(std::memory_order_relaxed);
        const auto maximum = std::numeric_limits<std::uint64_t>::max();
        while (token != maximum) {
            if (nextScope.compare_exchange_weak(token, token + 1, std::memory_order_relaxed))
                return token;
        }
        return 0;
    }
    template <class Context>
    inline static char kind{};
    inline static std::atomic<std::uint64_t> nextScope{1};
    inline static thread_local CallbackScope* activeScope{};
    CallbackScope* const previous_{activeScope};
    void* const context_{};
    const char* const kind_{};
    const std::uint64_t token_{};
};

struct RetireHost {
    void (*callback)(void*);
    void operator()(void* state) const noexcept {
        const CallbackScope guard;
        callback(state);
    }
};
using HostState = std::unique_ptr<void, RetireHost>;
}
