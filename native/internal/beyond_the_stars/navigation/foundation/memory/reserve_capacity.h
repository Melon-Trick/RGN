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

} // namespace beyond_the_stars::foundation_detail
