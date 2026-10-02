#pragma once
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/native_api.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string_view>

namespace rgn::ffi_detail {
template <class Count>
RgnNavigationStatus copyText(std::string_view text, char* output, Count capacity, Count* count) {
    if (!count || (!output && capacity))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid text buffer");
    *count = static_cast<Count>(text.size());
    if (!output && capacity == 0)
        return RGN_NAVIGATION_SUCCESS;
    if (capacity < text.size())
        return RGN_NAVIGATION_BUDGET_EXCEEDED;
    std::copy(text.begin(), text.end(), output);
    return RGN_NAVIGATION_SUCCESS;
}
template <class T>
bool validBuffer(const T* data, uint64_t count) {
    return (data || count == 0) && count <= std::numeric_limits<std::size_t>::max() / sizeof(T);
}
// Every bulk reader uses the same overflow-safe range contract. Validate the whole request
// before writing so callers never receive a partially copied buffer on an invalid request.
template <typename Input, typename Output, typename Convert>
RgnNavigationStatus copyRange(std::span<const Input> source,
                              uint64_t first,
                              uint64_t count,
                              Output* output,
                              Convert convert) {
    using namespace rgn::ffi_detail;
    if (first > source.size() || count > source.size() - first || (!output && count != 0)
        || count > std::numeric_limits<std::size_t>::max() / sizeof(Output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid copy range");
    for (std::size_t index = 0; index < static_cast<std::size_t>(count); ++index)
        output[index] = convert(source[static_cast<std::size_t>(first) + index]);
    return RGN_NAVIGATION_SUCCESS;
}

} // namespace rgn::ffi_detail
