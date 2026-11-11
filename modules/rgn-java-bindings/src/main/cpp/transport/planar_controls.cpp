// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "plan.h"
#include <rgn/world/planar_controls.h>
#include <cstring>

extern "C" RgnStatus rgnSelectPlanarControlsDetailed(const RgnPlanarControlInput* input,
                                                     RgnPlanarControlSelection* output) {
    if (!output)
        return rgnInvalid;
    // Clear ABI padding as well as fields: rejected output is deterministic.
    std::memset(output, 0, sizeof(*output));
    if (!input || input->diagonal > 1 || input->reserved != 0)
        return rgnInvalid;
    using rgn_java::vector;
    const auto result = rgn::selectPlanarControls(vector(input->desired),
                                                  vector(input->viewForward),
                                                  {vector(input->up),
                                                   input->minimumPlanarFraction,
                                                   input->tieTolerance,
                                                   input->diagonal != 0});
    RgnStatus status = rgnInvalid;
    switch (result.status) {
        case rgn::PlanarControlStatus::ready:
            output->selection = rgnPlanarReady;
            status = rgnReady;
            break;
        case rgn::PlanarControlStatus::neutral:
            output->selection = rgnPlanarNeutral;
            status = rgnAbsent;
            break;
        case rgn::PlanarControlStatus::invalidView:
            output->selection = rgnPlanarInvalidView;
            break;
        case rgn::PlanarControlStatus::invalidInput:
            output->selection = rgnPlanarInvalidInput;
            break;
        case rgn::PlanarControlStatus::invalidSettings:
            output->selection = rgnPlanarInvalidSettings;
            break;
    }
    if (output->selection == rgnPlanarUnavailable)
        return rgnNativeFailure;
    output->axes = {result.axes.longitudinal, result.axes.lateral};
    output->forward = rgn_java::wire(result.frame.forward);
    output->right = rgn_java::wire(result.frame.right);
    return status;
}

extern "C" RgnStatus rgnSelectPlanarControls(const RgnPlanarControlInput* input,
                                             RgnPlanarControlAxes* axes) {
    if (!axes)
        return rgnInvalid;
    *axes = {};
    // Fixed-size projection: O(1) stack/time, no heap or retained state. The
    // single kernel calculation and host observation/application are separate.
    RgnPlanarControlSelection result{};
    const auto status = rgnSelectPlanarControlsDetailed(input, &result);
    *axes = result.axes;
    return status;
}
