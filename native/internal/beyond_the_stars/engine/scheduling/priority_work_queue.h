#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <queue>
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

template <PrioritizedWork Work>
class PriorityWorkQueue final {
public:
    [[nodiscard]] bool empty() const noexcept {
        return pending_.empty();
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return pending_.size();
    }
    [[nodiscard]] bool atCapacity(std::size_t capacity) const noexcept {
        return size() >= capacity;
    }

    void push(Work work) {
        pending_.push(std::move(work));
    }

    [[nodiscard]] Work pop() {
        Work work = pending_.top();
        pending_.pop();
        return work;
    }

private:
    std::priority_queue<Work, std::vector<Work>, StablePriorityOrder<Work>> pending_;
};

} // namespace beyond_the_stars::runtime_detail
