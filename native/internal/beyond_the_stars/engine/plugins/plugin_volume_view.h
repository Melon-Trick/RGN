#pragma once
#include <beyond_the_stars/plugin_api.h>
namespace beyond_the_stars {
class Volume;
namespace plugin_detail {
/// Borrows a read-only volume; the caller retains its owner until the view expires.
[[nodiscard]] BtsPluginVolumeView makeVolumeView(const Volume& volume);
} // namespace plugin_detail
} // namespace beyond_the_stars
