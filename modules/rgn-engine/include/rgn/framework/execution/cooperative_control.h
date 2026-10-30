#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace rgn::execution_detail {
using CancellationSignal = std::shared_ptr<const std::atomic_bool>;

/// Synchronous borrowed view. Signal owners and the runtime span must outlive
/// polling; the collection must not be mutated concurrently. Atomic flags may
/// change concurrently. Relaxed polling is a signal, not a payload publication fence.
struct CancellationView {
    const std::atomic_bool* primary{};
    std::span<const CancellationSignal> runtime;

    [[nodiscard]] bool requested() const noexcept {
        if (primary && primary->load(std::memory_order_relaxed))
            return true;
        for (const auto& flag : runtime)
            if (flag && flag->load(std::memory_order_relaxed))
                return true;
        return false;
    }
};

/// Retain each runtime signal once, in insertion order. Null is ignored. A failed
/// vector allocation preserves the existing collection and propagates the error.
inline void retainCancellationSignal(std::vector<CancellationSignal>& signals,
                                     CancellationSignal signal) {
    if (!signal)
        return;
    for (const auto& existing : signals)
        if (existing == signal)
            return;
    signals.push_back(std::move(signal));
}

enum class Interruption {
    none,
    cancelled,
    timedOut
};

/// Cancellation has precedence. A max deadline is disabled; neither it nor an
/// already requested cancellation reads the clock. Finite deadlines poll normally.
/// Domain adapters own status/error translation and any observer callbacks.
[[nodiscard]] inline Interruption
interruption(CancellationView cancellation,
             std::chrono::steady_clock::time_point deadline) noexcept {
    if (cancellation.requested())
        return Interruption::cancelled;
    if (deadline != std::chrono::steady_clock::time_point::max()
        && std::chrono::steady_clock::now() >= deadline)
        return Interruption::timedOut;
    return Interruption::none;
}
} // namespace rgn::execution_detail
