#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <utility>

namespace beyond_the_stars {

namespace foundation_detail {
/// Distinguishes admission refusal from an upstream allocator failure.
class MemoryBudgetExceeded final : public std::bad_alloc {
public:
    [[nodiscard]] const char* what() const noexcept override {
        return "shared memory admission budget exceeded";
    }
};

template <typename T>
class SharedBudgetAllocator;
} // namespace foundation_detail

/// Shared admission ledger for retained allocations, not process RSS or heap bookkeeping.
/// Reservations follow storage ownership, including snapshots that outlive Engine. Atomic
/// subtraction-based admission avoids overflow; failed growth leaves the old reservation intact.
/// Atomic admission/resizing/releasing do not allocate; reserve() may invoke a reclaim policy.
/// Distinct reservations may be used concurrently; one reservation requires exclusive ownership.
class RetainedMemoryBudget {
    template <typename T>
    friend class foundation_detail::SharedBudgetAllocator;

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

    explicit RetainedMemoryBudget(std::size_t maximum);
    virtual ~RetainedMemoryBudget() = default;
    RetainedMemoryBudget(const RetainedMemoryBudget&) = delete;
    RetainedMemoryBudget& operator=(const RetainedMemoryBudget&) = delete;
    RetainedMemoryBudget(RetainedMemoryBudget&&) = delete;
    RetainedMemoryBudget& operator=(RetainedMemoryBudget&&) = delete;
    /// Pure atomic admission; use while holding a participant lock to avoid recursive reclamation.
    [[nodiscard]] std::optional<Reservation> tryReserve(std::size_t bytes) const noexcept {
        if (!state_->acquire(bytes))
            return std::nullopt;
        return Reservation(state_, bytes);
    }
    /// Reclaims optional storage only after atomic admission fails. No ledger lock is held.
    [[nodiscard]] std::optional<Reservation> reserve(std::size_t bytes) const {
        auto result = tryReserve(bytes);
        if (!result && bytes <= maximum() && reclaim(bytes))
            result = tryReserve(bytes);
        return result;
    }
    [[nodiscard]] std::size_t used() const noexcept {
        return state_->used.load(std::memory_order_relaxed);
    }
    [[nodiscard]] std::size_t maximum() const noexcept {
        return state_->maximum;
    }
    /// Admits an immutable payload once per object address and budget. Returned aliases share its
    /// lease until their last copy dies, independently of this ledger's lifetime. The original
    /// pointer and payload byte extent must stay immutable. A conflicting extent is rejected.
    /// Registry/owner payload is included; allocator metadata/bucket capacity is excluded.
    /// Average O(1); may allocate and reclaim optional storage, never under the registry lock.
    template <typename T>
    [[nodiscard]] std::shared_ptr<const T> retainShared(const std::shared_ptr<const T>& payload,
                                                        std::size_t bytes) const {
        auto retained = retainSharedPayload(payload, bytes);
        return retained ? std::shared_ptr<const T>(std::move(retained), payload.get()) : nullptr;
    }
    /// Number of live shared payload owners; expired owners remove their registry entry.
    [[nodiscard]] std::size_t sharedPayloadCount() const;

protected:
    /// A resource owner may release expendable payload; must not recursively call reserve().
    virtual bool reclaim(std::size_t) const {
        return false;
    }

private:
    struct SharedPayloadState;
    [[nodiscard]] std::shared_ptr<const void>
    retainSharedPayload(const std::shared_ptr<const void>& payload, std::size_t bytes) const;
    std::shared_ptr<State> state_;
    std::shared_ptr<SharedPayloadState> sharedPayloads_;
};

} // namespace beyond_the_stars
