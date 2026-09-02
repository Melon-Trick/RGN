#pragma once

#include <atomic>
#include <memory>
#include <utility>

namespace beyond_the_stars::foundation_detail {

/// Portable atomic publication for immutable shared snapshots.
///
/// Some supported libc++ releases do not yet provide the C++20
/// std::atomic<std::shared_ptr<T>> specialization. The standardized free
/// functions preserve the same lifetime and memory-order guarantees there.
template <typename T>
class AtomicSharedPtr final {
public:
    explicit AtomicSharedPtr(std::shared_ptr<T> initial) noexcept : value_(std::move(initial)) {}

    AtomicSharedPtr(const AtomicSharedPtr&) = delete;
    AtomicSharedPtr& operator=(const AtomicSharedPtr&) = delete;
    AtomicSharedPtr(AtomicSharedPtr&&) = delete;
    AtomicSharedPtr& operator=(AtomicSharedPtr&&) = delete;
    ~AtomicSharedPtr() = default;

    [[nodiscard]] std::shared_ptr<T> load() const noexcept {
#if defined(__cpp_lib_atomic_shared_ptr) && __cpp_lib_atomic_shared_ptr >= 201711L
        return value_.load(std::memory_order_acquire);
#else
        return std::atomic_load_explicit(&value_, std::memory_order_acquire);
#endif
    }

    void store(std::shared_ptr<T> replacement) noexcept {
#if defined(__cpp_lib_atomic_shared_ptr) && __cpp_lib_atomic_shared_ptr >= 201711L
        value_.store(std::move(replacement), std::memory_order_release);
#else
        std::atomic_store_explicit(&value_, std::move(replacement), std::memory_order_release);
#endif
    }

private:
#if defined(__cpp_lib_atomic_shared_ptr) && __cpp_lib_atomic_shared_ptr >= 201711L
    std::atomic<std::shared_ptr<T>> value_;
#else
    std::shared_ptr<T> value_;
#endif
};

} // namespace beyond_the_stars::foundation_detail
