// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <rgn/world/planar_controls.h>

extern "C" RgnStatus rgnSelectPlanarControls(const RgnPlanarControlInput* input,
                                             RgnPlanarControlAxes* axes) {
    if (!axes)
        return rgnInvalid;
    *axes = {};
    if (!input || input->diagonal > 1 || input->reserved != 0)
        return rgnInvalid;
    using rgn_java::vector;
    const auto result = rgn::selectPlanarControls(vector(input->desired),
                                                  vector(input->viewForward),
                                                  {vector(input->up),
                                                   input->minimumPlanarFraction,
                                                   input->tieTolerance,
                                                   input->diagonal != 0});
    switch (result.status) {
        case rgn::PlanarControlStatus::ready:
            *axes = {result.axes.longitudinal, result.axes.lateral};
            return rgnReady;
        case rgn::PlanarControlStatus::neutral:
            return rgnAbsent;
        case rgn::PlanarControlStatus::invalidView:
        case rgn::PlanarControlStatus::invalidInput:
        case rgn::PlanarControlStatus::invalidSettings:
            return rgnInvalid;
    }
    return rgnNativeFailure;
}
