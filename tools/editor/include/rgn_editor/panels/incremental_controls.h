#pragma once

#include <rgn/planning/incremental/navigation_incremental_routes.h>

namespace rgn_editor {
/// GUI adapter over borrowed graph-routing settings. Edits only the selected fields;
/// preserves unsupported choices for the owning native capability check. Provider
/// capture/flow controls and application mutation notifications belong to callers.
bool drawIncrementalGraphControls(rgn::NavigationIncrementalSettings& settings);
} // namespace rgn_editor
