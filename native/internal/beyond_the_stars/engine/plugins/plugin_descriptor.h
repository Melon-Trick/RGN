#pragma once
#include <beyond_the_stars/plugin_api.h>

#include <optional>
#include <string>
namespace beyond_the_stars::plugin_detail {
inline constexpr std::size_t maximumPluginStringSize = 1024;
template <typename Structure>
bool validStructure(const Structure* value, std::size_t minimumSize) noexcept {
    return value && value->struct_size >= minimumSize
           && value->struct_version == BTS_PLUGIN_STRUCT_VERSION_1;
}

inline std::optional<std::string> copyString(BtsPluginStringView value,
                                             std::size_t maximumSize = maximumPluginStringSize) {
    if (!value.data || value.size == 0 || value.size > maximumSize)
        return std::nullopt;
    return std::string(value.data, value.size);
}

} // namespace beyond_the_stars::plugin_detail
