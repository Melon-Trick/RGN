// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.controls;

import java.io.IOException;
import java.nio.file.Path;
import rgn.support.Status;
import rgn.geometry.Vec3;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.jni.motion.NativePlanarControls;

/** Native geometry for host directional actions relative to an effective view. */
public final class PlanarControls {
    public record
        Settings(Vec3 up, double minimumPlanarFraction, double tieTolerance, boolean diagonal) {
        public boolean valid() { return NativePlanarControls.valid(this); }
    }

    /** Native selection outcome; UNAVAILABLE means the wire was rejected before calculation. */
    public enum Detail {
        UNAVAILABLE,
        READY,
        NEUTRAL,
        INVALID_VIEW,
        INVALID_INPUT,
        INVALID_SETTINGS
    }
    /** Exact native basis values; neutral and invalid selections carry a zero frame. */
    public record Frame(Vec3 forward, Vec3 right) {
        /** Native combination, including diagonal scaling; axes are signed integers. */
        public Vec3 direction(int longitudinal, int lateral) {
            return NativePlanarControls.direction(this, longitudinal, lateral);
        }
    }
    /** Signed unit steps along forward and right. Neutral and invalid results hold zero axes. */
    public record
        Selection(Status status, Detail detail, int longitudinal, int lateral, Frame frame) {}

    private PlanarControls() {}

    public static PlanarControls load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new PlanarControls();
    }

    /** The host owns freshness, action associations and the resulting movement. */
    public Selection select(Vec3 desired, Vec3 viewForward, Settings settings) {
        return NativePlanarControls.select(desired, viewForward, settings);
    }

    /** One native response step. The host validates and applies the proposed input. */
    public PlanarDrive.Result drive(PlanarDrive.Settings settings, PlanarDrive.Input input) {
        return NativePlanarControls.drive(settings, input);
    }
}
