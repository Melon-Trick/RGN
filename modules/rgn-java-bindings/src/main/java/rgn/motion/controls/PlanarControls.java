// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.controls;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.nio.file.Path;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPlanarControlAxes;
import rgn.internal.ffm.RgnPlanarControlInput;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;

/** Native geometry for host directional actions relative to an effective view. */
public final class PlanarControls {
    public record
        Settings(Vec3 up, double minimumPlanarFraction, double tieTolerance, boolean diagonal) {}

    /** Signed unit steps along forward and right. Neutral and invalid results hold zero axes. */
    public record Selection(Status status, int longitudinal, int lateral) {}

    private PlanarControls() {}

    public static PlanarControls load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new PlanarControls();
    }

    /** The host owns freshness, action associations and the resulting movement. */
    public Selection select(Vec3 desired, Vec3 viewForward, Settings settings) {
        try (var call = Arena.ofConfined()) {
            var input = RgnPlanarControlInput.allocate(call);
            var output = RgnPlanarControlAxes.allocate(call);
            GeometryWire.write(RgnPlanarControlInput.desired(input), desired);
            GeometryWire.write(RgnPlanarControlInput.viewForward(input), viewForward);
            GeometryWire.write(RgnPlanarControlInput.up(input), settings.up());
            RgnPlanarControlInput.minimumPlanarFraction(input, settings.minimumPlanarFraction());
            RgnPlanarControlInput.tieTolerance(input, settings.tieTolerance());
            RgnPlanarControlInput.diagonal(input, settings.diagonal() ? 1 : 0);
            var status = NativeStatus.decode(RgnNative.rgnSelectPlanarControls(input, output));
            return new Selection(status, RgnPlanarControlAxes.longitudinal(output),
                RgnPlanarControlAxes.lateral(output));
        }
    }
}
