#pragma once

#include <cstddef>
#include <system_error>
#include <thread>
#include <type_traits>
#include <vector>

namespace beyond_the_stars::foundation_detail {
/// Drain a caller-owned work queue with at most count simultaneous consumers, including the
/// caller. All consumers join before borrowed data can disappear. A thread-launch refusal falls
/// back to the available workers; each consumer owns its domain-specific failure reporting.
template <class Consumer>
void consumeWithWorkers(std::size_t count, const Consumer& consume) {
    static_assert(std::is_nothrow_invocable_v<const Consumer&>);
    if (!count)
        return;
    std::vector<std::jthread> workers;
    workers.reserve(count - 1);
    for (std::size_t i = 1; i < count; ++i) {
        try {
            workers.emplace_back(consume);
        } catch (const std::system_error&) {
            break;
        }
    }
    consume();
}
} // namespace beyond_the_stars::foundation_detail
