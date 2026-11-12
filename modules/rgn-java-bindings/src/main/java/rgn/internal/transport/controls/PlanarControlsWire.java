// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.controls;

import java.lang.foreign.Arena;
import java.lang.foreign.ValueLayout;
import rgn.geometry.GeometryException;
import rgn.support.Status;
import rgn.internal.ffm.RgnVec3;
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
    public static boolean valid(Settings settings) {
        try (var call = Arena.ofConfined()) {
            var input = RgnPlanarControlInput.allocate(call);
            GeometryWire.write(RgnPlanarControlInput.up(input), settings.up());
            RgnPlanarControlInput.minimumPlanarFraction(input, settings.minimumPlanarFraction());
            RgnPlanarControlInput.tieTolerance(input, settings.tieTolerance());
            RgnPlanarControlInput.diagonal(input, settings.diagonal() ? 1 : 0);
            var output = call.allocate(ValueLayout.JAVA_INT);
            var status = NativeStatus.decode(RgnNative.rgnPlanarSettingsValid(input, output));
            if (status != Status.READY)
                throw new GeometryException(status);
            int value = output.get(ValueLayout.JAVA_INT, 0);
            if (value < 0 || value > 1)
                throw new LinkageError("Invalid planar validity");
            return value != 0;
        }
    }
    public static Vec3 direction(Frame frame, int longitudinal, int lateral) {
        try (var call = Arena.ofConfined()) {
            var forward = RgnVec3.allocate(call);
            var right = RgnVec3.allocate(call);
            var output = RgnVec3.allocate(call);
            GeometryWire.write(forward, frame.forward());
            GeometryWire.write(right, frame.right());
            var status = NativeStatus.decode(
                RgnNative.rgnPlanarFrameDirection(forward, right, longitudinal, lateral, output));
            if (status != Status.READY)
                throw new GeometryException(status);
            return GeometryWire.point(output);
        }
    }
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
