#pragma once
#include <beyond_the_stars/ffi/native_api_internal.h>

#include <span>

namespace beyond_the_stars::ffi_detail {
template <class T>
bool validBuffer(const T* data, uint64_t count) {
    return (data || count == 0) && count <= std::numeric_limits<std::size_t>::max() / sizeof(T);
}
// Every bulk reader uses the same overflow-safe range contract. Validate the whole request
// before writing so callers never receive a partially copied buffer on an invalid request.
template <typename Input, typename Output, typename Convert>
BtsNavigationStatus copyRange(std::span<const Input> source,
                              uint64_t first,
                              uint64_t count,
                              Output* output,
                              Convert convert) {
    using namespace beyond_the_stars::ffi_detail;
    if (first > source.size() || count > source.size() - first || (!output && count != 0)
        || count > std::numeric_limits<std::size_t>::max() / sizeof(Output))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid copy range");
    for (std::size_t index = 0; index < static_cast<std::size_t>(count); ++index)
        output[index] = convert(source[static_cast<std::size_t>(first) + index]);
    return BTS_NAVIGATION_SUCCESS;
}

} // namespace beyond_the_stars::ffi_detail
