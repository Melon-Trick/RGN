#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>

#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>

namespace beyond_the_stars {

struct RetainedMemoryBudget::SharedPayloadState {
    struct Entry {
        std::weak_ptr<const void> owner;
        const void* identity{};
        std::size_t bytes{};
    };
    std::mutex mutex;
    std::unordered_map<const void*, Entry> entries;
};

RetainedMemoryBudget::RetainedMemoryBudget(std::size_t maximum)
    : state_(std::make_shared<State>(maximum)),
      sharedPayloads_(std::make_shared<SharedPayloadState>()) {}

std::shared_ptr<const void>
RetainedMemoryBudget::retainSharedPayload(const std::shared_ptr<const void>& payload,
                                          std::size_t bytes) const {
    if (!payload)
        return {};
    {
        std::scoped_lock lock(sharedPayloads_->mutex);
        const auto found = sharedPayloads_->entries.find(payload.get());
        if (found != sharedPayloads_->entries.end()) {
            if (found->second.bytes != bytes)
                return {};
            if (auto owner = found->second.owner.lock())
                return {std::move(owner), payload.get()};
        }
    }
    struct Owner {
        Owner() = default;
        Owner(const Owner&) = delete;
        Owner& operator=(const Owner&) = delete;
        Owner(Owner&&) = delete;
        Owner& operator=(Owner&&) = delete;
        // The lease dies after the original payload. Registry entries are weak, never a cycle.
        Reservation reservation;
        std::shared_ptr<const void> payload;
        std::shared_ptr<SharedPayloadState> registry;
        bool registered{};
        ~Owner() {
            if (!registered)
                return;
            std::scoped_lock lock(registry->mutex);
            const auto entry = registry->entries.find(payload.get());
            if (entry != registry->entries.end() && entry->second.identity == this)
                registry->entries.erase(entry);
        }
    };
    constexpr auto overhead = sizeof(Owner) + sizeof(SharedPayloadState::Entry) + sizeof(void*);
    if (bytes > std::numeric_limits<std::size_t>::max() - overhead)
        return {};
    const auto chargedBytes = bytes + overhead;
    // A candidate is not registered until insertion succeeds. Failure cleanup cannot reenter
    // the mutex below; destruction of an existing published owner happens outside that lock.
    auto candidate = std::make_shared<Owner>();
    candidate->payload = payload;
    candidate->registry = sharedPayloads_;
    const auto publish = [&](Reservation reservation) {
        candidate->reservation = std::move(reservation);
        sharedPayloads_->entries.insert_or_assign(
            payload.get(), SharedPayloadState::Entry{candidate, candidate.get(), bytes});
        candidate->registered = true;
        return std::shared_ptr<const void>(candidate, payload.get());
    };
    {
        std::scoped_lock lock(sharedPayloads_->mutex);
        const auto found = sharedPayloads_->entries.find(payload.get());
        if (found != sharedPayloads_->entries.end()) {
            if (found->second.bytes != bytes)
                return {};
            if (auto owner = found->second.owner.lock())
                return {std::move(owner), payload.get()};
        }
        if (auto reservation = tryReserve(chargedBytes))
            return publish(std::move(*reservation));
    }
    // Reclaiming cache entries may destroy other shared owners: never hold the registry mutex.
    auto reservation = reserve(chargedBytes);
    std::scoped_lock lock(sharedPayloads_->mutex);
    const auto found = sharedPayloads_->entries.find(payload.get());
    if (found != sharedPayloads_->entries.end()) {
        if (found->second.bytes != bytes)
            return {};
        if (auto owner = found->second.owner.lock())
            return {std::move(owner), payload.get()};
    }
    return reservation ? publish(std::move(*reservation)) : nullptr;
}

std::size_t RetainedMemoryBudget::sharedPayloadCount() const {
    std::scoped_lock lock(sharedPayloads_->mutex);
    return sharedPayloads_->entries.size();
}

} // namespace beyond_the_stars
