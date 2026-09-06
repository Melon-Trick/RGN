#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars::engine_detail {

/// Shared admission ledger for retained payload, not process RSS or allocator overhead.
/// Reservations follow storage ownership, including snapshots that outlive Engine. Atomic
/// subtraction-based admission avoids overflow; failed growth leaves the old reservation intact.
/// No allocations occur when reserving/resizing/releasing; only ledger creation allocates.
/// Distinct reservations may be used concurrently; one reservation requires exclusive ownership.
class RetainedMemoryBudget {
    struct State {
        explicit State(std::size_t limit) : maximum(limit) {}
        const std::size_t maximum;
        std::atomic_size_t used;
        bool acquire(std::size_t bytes) noexcept {
            auto current = used.load(std::memory_order_relaxed);
            do {
                if (bytes > maximum - current)
                    return false;
            } while (
                !used.compare_exchange_weak(current, current + bytes, std::memory_order_relaxed));
            return true;
        }
    };

public:
    class Reservation {
    public:
        Reservation() = default;
        ~Reservation() {
            release();
        }
        Reservation(const Reservation&) = delete;
        Reservation& operator=(const Reservation&) = delete;
        Reservation(Reservation&& other) noexcept
            : state_(std::move(other.state_)), bytes_(std::exchange(other.bytes_, 0)) {}
        Reservation& operator=(Reservation&& other) noexcept {
            if (this != &other) {
                release();
                state_ = std::move(other.state_);
                bytes_ = std::exchange(other.bytes_, 0);
            }
            return *this;
        }
        bool resize(std::size_t bytes) noexcept {
            if (!state_)
                return bytes == 0;
            if (bytes > bytes_ && !state_->acquire(bytes - bytes_))
                return false;
            if (bytes < bytes_)
                state_->used.fetch_sub(bytes_ - bytes, std::memory_order_relaxed);
            bytes_ = bytes;
            return true;
        }
        [[nodiscard]] std::size_t bytes() const noexcept {
            return bytes_;
        }

    private:
        friend class RetainedMemoryBudget;
        Reservation(std::shared_ptr<State> state, std::size_t bytes) noexcept
            : state_(std::move(state)), bytes_(bytes) {}
        void release() noexcept {
            if (state_)
                state_->used.fetch_sub(std::exchange(bytes_, 0), std::memory_order_relaxed);
        }
        std::shared_ptr<State> state_;
        std::size_t bytes_{};
    };

    explicit RetainedMemoryBudget(std::size_t maximum) : state_(std::make_shared<State>(maximum)) {}
    [[nodiscard]] std::optional<Reservation> reserve(std::size_t bytes) const noexcept {
        if (!state_->acquire(bytes))
            return std::nullopt;
        return Reservation(state_, bytes);
    }
    [[nodiscard]] std::size_t used() const noexcept {
        return state_->used.load(std::memory_order_relaxed);
    }
    [[nodiscard]] std::size_t maximum() const noexcept {
        return state_->maximum;
    }

private:
    std::shared_ptr<State> state_;
};

} // namespace beyond_the_stars::engine_detail
