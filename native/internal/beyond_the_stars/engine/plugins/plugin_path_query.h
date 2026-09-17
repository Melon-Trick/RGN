#pragma once
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/plugin_api.h>
namespace beyond_the_stars {
class Volume;
}
namespace beyond_the_stars::plugin_detail {
/// Copies an existing complete native result into the active writer; no FFI handle dependency.
BtsPluginStatus writePathResult(const BtsPluginPathRequest*, const Path*);
PathResult
invokePlanner(const BtsPluginPlannerDescriptor&, const Volume*, Vec3, Vec3, const QueryOptions&);
}
