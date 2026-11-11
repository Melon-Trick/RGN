// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.controls;

import java.lang.foreign.Arena;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPlanarControlAxes;
import rgn.internal.ffm.RgnPlanarControlSelection;
import rgn.internal.ffm.RgnPlanarControlInput;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.motion.controls.PlanarControls.Settings;
import rgn.motion.controls.PlanarControls.Selection;
import rgn.motion.controls.PlanarControls.Detail;
import rgn.motion.controls.PlanarControls.Frame;

/** Fixed-size protocol only; basis construction and action ranking remain native. */
public final class PlanarControlsWire {
    private PlanarControlsWire() {}
    public static Selection select(Vec3 desired, Vec3 viewForward, Settings settings) {
        try (var call = Arena.ofConfined()) {
            var input = RgnPlanarControlInput.allocate(call);
            var output = RgnPlanarControlSelection.allocate(call);
            GeometryWire.write(RgnPlanarControlInput.desired(input), desired);
            GeometryWire.write(RgnPlanarControlInput.viewForward(input), viewForward);
            GeometryWire.write(RgnPlanarControlInput.up(input), settings.up());
            RgnPlanarControlInput.minimumPlanarFraction(input, settings.minimumPlanarFraction());
            RgnPlanarControlInput.tieTolerance(input, settings.tieTolerance());
            RgnPlanarControlInput.diagonal(input, settings.diagonal() ? 1 : 0);
            var status =
                NativeStatus.decode(RgnNative.rgnSelectPlanarControlsDetailed(input, output));
            int code = RgnPlanarControlSelection.selection(output);
            Detail detail;
            if (code == RgnNative.rgnPlanarUnavailable())
                detail = Detail.UNAVAILABLE;
            else if (code == RgnNative.rgnPlanarReady())
                detail = Detail.READY;
            else if (code == RgnNative.rgnPlanarNeutral())
                detail = Detail.NEUTRAL;
            else if (code == RgnNative.rgnPlanarInvalidView())
                detail = Detail.INVALID_VIEW;
            else if (code == RgnNative.rgnPlanarInvalidInput())
                detail = Detail.INVALID_INPUT;
            else if (code == RgnNative.rgnPlanarInvalidSettings())
                detail = Detail.INVALID_SETTINGS;
            else
                throw new LinkageError("Unknown RGN planar selection tag: " + code);
            var axes = RgnPlanarControlSelection.axes(output);
            return new Selection(
                status, detail, RgnPlanarControlAxes.longitudinal(axes),
                RgnPlanarControlAxes.lateral(axes),
                new Frame(GeometryWire.point(RgnPlanarControlSelection.forward(output)),
                          GeometryWire.point(RgnPlanarControlSelection.right(output))));
        }
    }
}
