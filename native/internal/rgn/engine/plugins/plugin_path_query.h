#pragma once
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/plugin_api.h>
namespace rgn {
class Volume;
}
namespace rgn::plugin_detail {
/// Copies an existing complete native result into the active writer; no FFI handle dependency.
RgnPluginStatus writePathResult(const RgnPluginPathRequest*, const Path*);
PathResult
invokePlanner(const RgnPluginPlannerDescriptor&, const Volume*, Vec3, Vec3, const QueryOptions&);
} // namespace rgn::plugin_detail
