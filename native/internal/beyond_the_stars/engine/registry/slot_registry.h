#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <utility>
#include <vector>

namespace beyond_the_stars::registry_detail {

template <typename Value, typename Handle>
class SlotRegistry final {
public:
    [[nodiscard]] std::optional<Handle> insert(Value value) {
        std::unique_lock lock(mutex_);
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
        const auto index = static_cast<std::uint32_t>(slots_.size());
        slots_.push_back({1U, std::move(value)});
        ++size_;
        return Handle{index, 1U};
    }

    [[nodiscard]] bool erase(Handle handle) {
        std::unique_lock lock(mutex_);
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

    [[nodiscard]] bool replace(Handle handle, Value value) {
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
        std::unique_lock lock(mutex_);
        std::vector<std::uint32_t> reusable;
        reusable.reserve(slots_.size());
        for (std::size_t index = 0; index < slots_.size(); ++index) {
            Slot& slot = slots_[index];
            if (slot.value && slot.generation != std::numeric_limits<std::uint32_t>::max())
                ++slot.generation;
            if (slot.generation != std::numeric_limits<std::uint32_t>::max())
                reusable.push_back(static_cast<std::uint32_t>(index));
            slot.value.reset();
        }
        free_.swap(reusable);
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

    mutable std::shared_mutex mutex_;
    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_;
    std::size_t size_{};
};

} // namespace beyond_the_stars::registry_detail
