// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../journey.h"

namespace rgn::studio::navigation_detail {
NavigationDestinationBuild rankMixedDestinations(NavigationBuilder&,
                                                 const PreviewScene&,
                                                 simulation::SceneWorld&,
                                                 const JourneySettings&,
                                                 MovementBody,
                                                 MovementState,
                                                 std::span<const NavigationDestination>,
                                                 SourceRevision,
                                                 WorkContext&);
}
