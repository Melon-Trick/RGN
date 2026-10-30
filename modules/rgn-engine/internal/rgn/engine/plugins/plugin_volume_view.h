#pragma once
#include <rgn/plugin_api.h>
namespace rgn {
class Volume;
namespace plugin_detail {
/// Borrows a read-only volume; the caller retains its owner until the view expires.
[[nodiscard]] RgnPluginVolumeView makeVolumeView(const Volume& volume);
} // namespace plugin_detail
} // namespace rgn
