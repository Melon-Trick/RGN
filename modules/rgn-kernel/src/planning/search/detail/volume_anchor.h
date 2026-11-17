// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>
#include <rgn/world/volume.h>

namespace rgn::search_detail {
// Presence of an exact point in the covered free-leaf topology. Outside and
// known blocked are absent. Unknown/coarse coverage propagates explicitly.
SearchPresence volumeAnchorPresence(const Volume&, Vec3, SourceRevision, WorkContext&);
}
