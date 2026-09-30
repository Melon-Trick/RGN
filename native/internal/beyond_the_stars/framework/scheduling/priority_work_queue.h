#pragma once

#include <algorithm>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace beyond_the_stars::runtime_detail {

/// Shared stable-priority queue contract used by every native work scheduler.
/// Higher numeric priorities run first; equal priorities preserve submission order.
template <typename Work>
concept PrioritizedWork = requires(const Work& work) {
    { work.priority } -> std::convertible_to<int>;
    { work.sequence } -> std::convertible_to<std::uint64_t>;
};

template <PrioritizedWork Work>
struct StablePriorityOrder {
    [[nodiscard]] bool operator()(const Work& first, const Work& second) const noexcept {
        if (first.priority != second.priority)
            return first.priority < second.priority;
        return first.sequence > second.sequence;
    }
};

template <PrioritizedWork Work, typename Allocator = std::allocator<Work>>
class PriorityWorkQueue final {
public:
    // Work moves and destruction of moved-from Work must not invoke host code. Nothrow
    // alone cannot prove that contract (a small std::function may copy its callable).
    // Removal never allocates; nothrow moves preserve the heap on admission refusal.
    static_assert(std::is_nothrow_move_constructible_v<Work>
                  && std::is_nothrow_move_assignable_v<Work>);
    explicit PriorityWorkQueue(const Allocator& allocator = {}) : pending_(allocator) {}

    [[nodiscard]] bool empty() const noexcept {
        return pending_.empty();
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return pending_.size();
    }
    [[nodiscard]] bool atCapacity(std::size_t capacity) const noexcept {
        return size() >= capacity;
    }

    // Borrow until vector admission succeeds. On allocation failure the caller retains
    // the payload, so its owner can release host captures after leaving its lock.
    void push(Work&& work) {
        pending_.push_back(std::move(work));
        std::push_heap(pending_.begin(), pending_.end(), StablePriorityOrder<Work>{});
    }

    /// Detach every payload in dequeue order without allocating or destroying it. The
    /// caller releases the returned storage outside its lock; the allocator is preserved.
    [[nodiscard]] std::vector<Work, Allocator> takeAll() noexcept {
        static_assert(std::is_nothrow_copy_constructible_v<Allocator>);
        std::vector<Work, Allocator> retired(pending_.get_allocator());
        retired.swap(pending_);
        std::sort_heap(retired.begin(), retired.end(), StablePriorityOrder<Work>{});
        std::reverse(retired.begin(), retired.end());
        return retired;
    }

    [[nodiscard]] Work pop() noexcept {
        assert(!pending_.empty());
        std::pop_heap(pending_.begin(), pending_.end(), StablePriorityOrder<Work>{});
        Work work = std::move(pending_.back());
        pending_.pop_back();
        return work;
    }

    /// Transfer selected owners into empty, preadmitted caller storage. Insufficient
    /// capacity leaves both containers unchanged. Predicate must be pure and nonthrowing.
    /// Destruction of transferred payloads belongs to the caller, outside its locks.
    template <typename Predicate>
        requires std::is_nothrow_invocable_r_v<bool, Predicate&, const Work&>
    bool extractIf(Predicate predicate, std::vector<Work, Allocator>& retired) noexcept {
        if (!retired.empty())
            return false;
        const auto count = static_cast<std::size_t>(
            std::count_if(pending_.begin(), pending_.end(), std::ref(predicate)));
        if (count > retired.capacity())
            return false;
        if (count == 0)
            return true;
        std::size_t kept{};
        for (auto& work : pending_) {
            if (predicate(work))
                retired.push_back(std::move(work));
            else {
                if (&pending_[kept] != &work)
                    pending_[kept] = std::move(work);
                ++kept;
            }
        }
        pending_.erase(pending_.begin()
                           + static_cast<typename decltype(pending_)::difference_type>(kept),
                       pending_.end());
        std::make_heap(pending_.begin(), pending_.end(), StablePriorityOrder<Work>{});
        return true;
    }

private:
    std::vector<Work, Allocator> pending_;
};

} // namespace beyond_the_stars::runtime_detail
