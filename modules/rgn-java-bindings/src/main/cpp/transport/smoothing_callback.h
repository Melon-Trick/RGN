// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "navigation.h"
#include "../motion/smoothing/keys.h"
#include <rgn/motion/smoothing.h>

namespace rgn_java {

RgnNavigationSmoothingInfo smoothingInfo(const rgn::SmoothingSettings&) noexcept;
bool addSmoothing(rgn::SmoothingRegistry&, std::string, RgnSmoothingCallback, void*);
RgnStatus borrowSmoothingRegistry(const RgnSmoothingRegistry*,
                                  const rgn::SmoothingRegistry*&) noexcept;
}
