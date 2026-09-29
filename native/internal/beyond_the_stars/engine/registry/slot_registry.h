#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/reserve_capacity.h>
#include <beyond_the_stars/navigation/foundation/slot_generation.h>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <type_traits>
#include <utility>
#include <vector>

namespace beyond_the_stars::registry_detail {

template <typename Value, typename Handle>
class SlotRegistry final {
public:
    // Ownership transfer must leave the moved-from value safe to destroy without host callbacks.
    static_assert(std::is_nothrow_move_constructible_v<Value>);
    /// The borrowed resource must outlive the registry and batches. All resource use is under
    /// the writer lock; callers sharing it with other owners must serialize those owners too.
    explicit SlotRegistry(foundation_detail::BudgetMemoryResource* resource = nullptr)
        : resource_(resource), slots_(resource), free_(resource), retirement_(resource) {}

    /// Serializes writers while readers continue seeing the old registry until commit. Handles
    /// are provisional; values are staged privately. Capacity for commit and handle retirement
    /// is reserved before staging. Neither commit nor rollback allocates. In particular, const
    /// provider callbacks during graph preparation can inspect the old registry without deadlock.
    /// During the active batch, callbacks (including rejected argument destructors) may only
    /// read this registry. Mutating reentrance is supported after publication/rollback releases
    /// its writer lock, not while provisional handles are being prepared. The owner/resource
    /// must outlive the batch and may not be destroyed or moved by a callback.
    class InsertionBatch final {
    public:
        InsertionBatch(const InsertionBatch&) = delete;
        InsertionBatch& operator=(const InsertionBatch&) = delete;
        InsertionBatch(InsertionBatch&&) = delete;
        InsertionBatch& operator=(InsertionBatch&&) = delete;
        ~InsertionBatch() {
            if (owner_) {
                std::unique_lock lock(owner_->mutex_);
                for (const auto& pending : pending_) {
                    const auto handle = pending.handle;
                    if (handle.index() == owner_->slots_.size()) {
                        owner_->slots_.push_back({handle.generation(), std::nullopt});
                        owner_->free_.push_back(handle.index());
                    }
                    if (!foundation_detail::retireSlotGeneration(
                            owner_->slots_[handle.index()].generation))
                        std::erase(owner_->free_, handle.index());
                }
            }
            // Values may own host callbacks. The batch storage still uses the borrowed
            // single-owner PMR resource, so release values outside locks and storage under it.
            writerLock_.unlock();
            pending_.clear();
            writerLock_.lock();
        }
        [[nodiscard]] bool valid() const noexcept {
            return owner_ != nullptr;
        }
        [[nodiscard]] std::optional<Handle> insert(Value value) {
            if (!owner_ || pending_.size() == maximum_)
                return std::nullopt;
            const auto ordinal = pending_.size();
            Handle handle;
            if (ordinal < owner_->free_.size()) {
                const auto index = owner_->free_[owner_->free_.size() - ordinal - 1];
                handle = Handle{index, owner_->slots_[index].generation};
            } else {
                handle = Handle{static_cast<std::uint32_t>(owner_->slots_.size() + ordinal
                                                           - owner_->free_.size()),
                                1U};
            }
            pending_.push_back({handle, std::move(value)});
            return handle;
        }
        void commit() noexcept {
            assert(owner_);
            static_assert(std::is_nothrow_move_constructible_v<Value>);
            std::unique_lock lock(owner_->mutex_);
            for (auto& pending : pending_) {
                const auto handle = owner_->insertLocked(std::move(pending.value));
                assert(handle && *handle == pending.handle);
                static_cast<void>(handle);
            }
            owner_ = nullptr;
        }

    private:
        friend class SlotRegistry;
        InsertionBatch(SlotRegistry& owner, std::size_t count)
            : writerLock_(owner.writerMutex_), owner_(&owner), maximum_(count),
              pending_(owner.slots_.get_allocator().resource()) {
            std::unique_lock lock(owner.mutex_);
            constexpr auto limit =
                static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max());
            if (count > limit - owner.slots_.size() + owner.free_.size()
                || count > owner.free_.max_size() - owner.free_.size()) {
                owner_ = nullptr;
                return;
            }
            pending_.reserve(count);
            const auto appended = count > owner.free_.size() ? count - owner.free_.size() : 0;
            // Every slot must be retireable, including live slots outside this batch. Admission
            // belongs to insertion; erase/clear and rollback cannot depend on free memory.
            foundation_detail::reserveGeometrically(owner.free_, owner.slots_.size() + appended);
            foundation_detail::reserveGeometrically(owner.retirement_,
                                                    owner.slots_.size() + appended);
            foundation_detail::reserveGeometrically(owner.slots_, owner.slots_.size() + appended);
        }
        struct Pending {
            Handle handle;
            Value value;
        };
        std::unique_lock<std::mutex> writerLock_;
        SlotRegistry* owner_;
        std::size_t maximum_;
        foundation_detail::BudgetVector<Pending> pending_;
    };

    [[nodiscard]] InsertionBatch beginInsertion(std::size_t count) {
        return InsertionBatch(*this, count);
    }

    [[nodiscard]] std::optional<Handle> insert(Value value) {
        std::scoped_lock writerLock(writerMutex_);
        std::unique_lock lock(mutex_);
        return insertLocked(std::move(value));
    }

private:
    [[nodiscard]] std::optional<Handle> insertLocked(Value&& value) {
        if (free_.empty()
            && slots_.size() >= static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()))
            return std::nullopt;
        // A concurrent clear may have borrowed the old scratch while releasing host owners.
        // Readmit its replacement before publishing a new value, never during cleanup.
        foundation_detail::reserveGeometrically(retirement_,
                                                slots_.size() + (free_.empty() ? 1 : 0));
        if (!free_.empty()) {
            const std::uint32_t index = free_.back();
            Slot& slot = slots_[index];
            slot.value.emplace(std::move(value));
            free_.pop_back();
            ++size_;
            return Handle{index, slot.generation};
        }
        foundation_detail::reserveGeometrically(free_, slots_.size() + 1);
        foundation_detail::reserveGeometrically(slots_, slots_.size() + 1);
        const auto index = static_cast<std::uint32_t>(slots_.size());
        slots_.push_back({1U, std::move(value)});
        ++size_;
        return Handle{index, 1U};
    }

    [[nodiscard]] bool eraseLocked(Handle handle, std::optional<Value>& retired) {
        Slot* slot = findLocked(handle);
        if (!slot)
            return false;
        if (foundation_detail::retireSlotGeneration(slot->generation))
            free_.push_back(handle.index());
        retired.emplace(std::move(*slot->value));
        slot->value.reset();
        --size_;
        return true;
    }

public:
    [[nodiscard]] bool erase(Handle handle) {
        std::optional<Value> retired;
        {
            std::scoped_lock writerLock(writerMutex_);
            std::unique_lock lock(mutex_);
            if (!eraseLocked(handle, retired))
                return false;
        }
        return true;
    }

    [[nodiscard]] bool replace(Handle handle, Value value) {
        std::optional<Value> retired;
        std::scoped_lock writerLock(writerMutex_);
        std::unique_lock lock(mutex_);
        Slot* slot = findLocked(handle);
        if (!slot)
            return false;
        retired.emplace(std::move(*slot->value));
        slot->value.emplace(std::move(value));
        return true;
    }

    [[nodiscard]] std::optional<Value> resolve(Handle handle) const {
        std::shared_lock lock(mutex_);
        const Slot* slot = findLocked(handle);
        return slot ? slot->value : std::nullopt;
    }

    [[nodiscard]] bool contains(Handle handle) const {
        std::shared_lock lock(mutex_);
        return findLocked(handle) != nullptr;
    }

    [[nodiscard]] std::size_t size() const {
        std::shared_lock lock(mutex_);
        return size_;
    }

    void clear() {
        foundation_detail::BudgetVector<Value> retired(resource_);
        {
            std::scoped_lock writerLock(writerMutex_);
            std::unique_lock lock(mutex_);
            if (size_ == 0)
                return;
            assert(free_.capacity() >= slots_.size() && retirement_.capacity() >= size_);
            retirement_.swap(retired);
            free_.clear();
            for (std::size_t index = 0; index < slots_.size(); ++index) {
                Slot& slot = slots_[index];
                if (slot.value) {
                    retired.push_back(std::move(*slot.value));
                    slot.value.reset();
                    static_cast<void>(foundation_detail::retireSlotGeneration(slot.generation));
                }
                if (slot.generation != 0)
                    free_.push_back(static_cast<std::uint32_t>(index));
            }
            size_ = 0;
        }
        releaseRetired(std::move(retired));
    }

private:
    void releaseRetired(foundation_detail::BudgetVector<Value>&& retired) {
        // The complete empty registry is visible before any owner is released. A callback
        // can read or publish new values; those values are not part of this clear operation.
        retired.clear();
        std::scoped_lock writerLock(writerMutex_);
        assert(retirement_.empty());
        if (retired.capacity() > retirement_.capacity())
            retired.swap(retirement_);
        // Buffer deallocation uses the same serialization as admission, without host owners.
        [[maybe_unused]] const auto storage = std::move(retired);
    }

    struct Slot {
        std::uint32_t generation{1U};
        std::optional<Value> value;
    };

    [[nodiscard]] Slot* findLocked(Handle handle) {
        if (!handle.valid() || handle.index() >= slots_.size())
            return nullptr;
        Slot& slot = slots_[handle.index()];
        return slot.generation == handle.generation() && slot.value ? &slot : nullptr;
    }

    [[nodiscard]] const Slot* findLocked(Handle handle) const {
        if (!handle.valid() || handle.index() >= slots_.size())
            return nullptr;
        const Slot& slot = slots_[handle.index()];
        return slot.generation == handle.generation() && slot.value ? &slot : nullptr;
    }

    foundation_detail::BudgetMemoryResource* const resource_;
    std::mutex writerMutex_;
    mutable std::shared_mutex mutex_;
    foundation_detail::BudgetVector<Slot> slots_;
    foundation_detail::BudgetVector<std::uint32_t> free_;
    foundation_detail::BudgetVector<Value> retirement_;
    std::size_t size_{};
};

} // namespace beyond_the_stars::registry_detail
