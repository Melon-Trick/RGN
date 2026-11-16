// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "population.h"
#include <vector>

namespace rgn_java::jni::avoidance {
rgn::NeighborBuild buildExternalNeighbors(JNIEnv&,
                                          jobject index,
                                          SourceState&,
                                          rgn::NeighborDescription,
                                          std::pmr::vector<rgn::NeighborObservation>,
                                          std::size_t maximumResults);
}
