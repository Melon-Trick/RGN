#pragma once

#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/reserve_capacity.h>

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
    /// The borrowed resource must outlive the registry and batches. All resource use is under
    /// the writer lock; callers sharing it with other owners must serialize those owners too.
    explicit SlotRegistry(foundation_detail::BudgetMemoryResource* resource = nullptr)
        : slots_(resource), free_(resource) {}

    /// Serializes writers while readers continue seeing the old registry until commit. Handles
    /// are provisional; values are staged privately. Capacity for commit and handle retirement
    /// is reserved before staging. Neither commit nor rollback allocates. In particular, const
    /// provider callbacks during graph preparation can inspect the old registry without deadlock.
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
                        owner_->slots_.push_back({2U, std::nullopt});
                        owner_->free_.push_back(handle.index());
                    } else {
                        auto& generation = owner_->slots_[handle.index()].generation;
                        if (generation == std::numeric_limits<std::uint32_t>::max())
                            std::erase(owner_->free_, handle.index());
                        else
                            ++generation;
                    }
                }
            }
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
    [[nodiscard]] std::optional<Handle> insertLocked(Value value) {
        if (!free_.empty()) {
            const std::uint32_t index = free_.back();
            Slot& slot = slots_[index];
            slot.value.emplace(std::move(value));
            free_.pop_back();
            ++size_;
            return Handle{index, slot.generation};
        }
        if (slots_.size() >= static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()))
            return std::nullopt;
        foundation_detail::reserveGeometrically(free_, slots_.size() + 1);
        const auto index = static_cast<std::uint32_t>(slots_.size());
        slots_.push_back({1U, std::move(value)});
        ++size_;
        return Handle{index, 1U};
    }

    [[nodiscard]] bool eraseLocked(Handle handle) {
        Slot* slot = findLocked(handle);
        if (!slot)
            return false;
        if (slot->generation != std::numeric_limits<std::uint32_t>::max()) {
            free_.push_back(handle.index());
            ++slot->generation;
        }
        slot->value.reset();
        --size_;
        return true;
    }

public:
    [[nodiscard]] bool erase(Handle handle) {
        std::scoped_lock writerLock(writerMutex_);
        std::unique_lock lock(mutex_);
        return eraseLocked(handle);
    }

    [[nodiscard]] bool replace(Handle handle, Value value) {
        std::scoped_lock writerLock(writerMutex_);
        std::unique_lock lock(mutex_);
        Slot* slot = findLocked(handle);
        if (!slot)
            return false;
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
        std::scoped_lock writerLock(writerMutex_);
        std::unique_lock lock(mutex_);
        // Insertion reserves enough retirement entries for all slots. Reuse that storage, not
        // a second temporary array: cleanup must also succeed after admission is exhausted.
        assert(free_.capacity() >= slots_.size());
        free_.clear();
        for (std::size_t index = 0; index < slots_.size(); ++index) {
            Slot& slot = slots_[index];
            if (slot.value && slot.generation != std::numeric_limits<std::uint32_t>::max())
                ++slot.generation;
            if (slot.generation != std::numeric_limits<std::uint32_t>::max())
                free_.push_back(static_cast<std::uint32_t>(index));
            slot.value.reset();
        }
        size_ = 0;
    }

private:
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

    std::mutex writerMutex_;
    mutable std::shared_mutex mutex_;
    foundation_detail::BudgetVector<Slot> slots_;
    foundation_detail::BudgetVector<std::uint32_t> free_;
    std::size_t size_{};
};

} // namespace beyond_the_stars::registry_detail
