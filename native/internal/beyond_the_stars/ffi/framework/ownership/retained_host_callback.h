#pragma once

namespace beyond_the_stars::ffi_detail {

/// Shared lifetime protocol for descriptors with user_data and paired retain/release hooks.
template <class Descriptor>
bool validCallbackOwnership(const Descriptor& value) noexcept {
    return (!!value.retain == !!value.release) && (!value.user_data || value.retain);
}

/// Copies the descriptor and owns exactly one host retention, without separate allocation.
/// Hooks must not throw. Callback data must remain immutable/thread-safe while retained.
template <class Descriptor>
class RetainedHostCallback {
public:
    explicit RetainedHostCallback(Descriptor settings) : settings_(settings) {
        if (settings_.retain)
            settings_.retain(settings_.user_data);
    }
    ~RetainedHostCallback() {
        if (settings_.release)
            settings_.release(settings_.user_data);
    }
    RetainedHostCallback(const RetainedHostCallback&) = delete;
    RetainedHostCallback& operator=(const RetainedHostCallback&) = delete;
    RetainedHostCallback(RetainedHostCallback&&) = delete;
    RetainedHostCallback& operator=(RetainedHostCallback&&) = delete;

    [[nodiscard]] const Descriptor& descriptor() const noexcept {
        return settings_;
    }

protected:
    Descriptor settings_;
};
} // namespace beyond_the_stars::ffi_detail
