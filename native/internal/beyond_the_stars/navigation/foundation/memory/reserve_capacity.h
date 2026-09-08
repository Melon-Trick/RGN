#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace beyond_the_stars::foundation_detail {

/// Prepare a non-allocating publication without turning repeated small batches into quadratic
/// growth. The usual vector guarantee applies on refusal; allocator admission includes old/new
/// buffers simultaneously. Saturating doubling avoids overflow, and reserve rejects oversize input.
template <typename T, typename Allocator>
void reserveGeometrically(std::vector<T, Allocator>& values, std::size_t required) {
    const auto capacity = values.capacity();
    if (required <= capacity)
        return;
    const auto growth = std::min(capacity, values.max_size() - capacity);
    values.reserve(std::max(required, capacity + growth));
}

/// Clone writer storage with at most one live-size of spare capacity. Do not duplicate a large
/// high-water allocation after most entries were removed. The caller keeps the original buffers
/// as a rollback checkpoint; successful mutations may release excess headroom.
template <typename T, typename Allocator>
std::vector<T, Allocator> copyWithBoundedHeadroom(const std::vector<T, Allocator>& source) {
    std::vector<T, Allocator> result(source.get_allocator());
    const auto maximum = source.size() + std::min(source.size(), source.max_size() - source.size());
    result.reserve(std::min(source.capacity(), maximum));
    result.insert(result.end(), source.begin(), source.end());
    return result;
}

} // namespace beyond_the_stars::foundation_detail
