// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnPlanarControlAxes;
import rgn.internal.ffm.RgnPlanarControlInput;
import rgn.internal.ffm.RgnPlanarControlSelection;
import rgn.internal.transport.FfmLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.motion.controls.PlanarControls;

public final class PlanarControlsFfmContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), X = new Vec3(1, 0, 0),
                              Y = new Vec3(0, 1, 0), Z = new Vec3(0, 0, 1);
    private static final double MINIMUM_PLANAR_FRACTION = .01;
    private static final double TIE_TOLERANCE = 1e-12;

    private PlanarControlsFfmContract() {}

    private static void require(boolean value, String description) {
        if (!value)
            throw new AssertionError(description);
    }

    private static void write(MemorySegment input, Vec3 desired, Vec3 view, Vec3 up) {
        GeometryWire.write(RgnPlanarControlInput.desired(input), desired);
        GeometryWire.write(RgnPlanarControlInput.viewForward(input), view);
        GeometryWire.write(RgnPlanarControlInput.up(input), up);
        RgnPlanarControlInput.minimumPlanarFraction(input, MINIMUM_PLANAR_FRACTION);
        RgnPlanarControlInput.tieTolerance(input, TIE_TOLERANCE);
        RgnPlanarControlInput.diagonal(input, 1);
        RgnPlanarControlInput.reserved(input, 0);
    }

    private static void compare(PlanarControls controls, MemorySegment input,
                                MemorySegment output) {
        Vec3[][] cases = {{X, X, Y}, {new Vec3(1, -1, 0), X, Z},         {ZERO, X, Y},
                          {X, Y, Y}, {new Vec3(Double.NaN, 0, 0), X, Y}, {X, X, ZERO}};
        int[] tags = {RgnNative.rgnPlanarReady(),        RgnNative.rgnPlanarReady(),
                      RgnNative.rgnPlanarNeutral(),      RgnNative.rgnPlanarInvalidView(),
                      RgnNative.rgnPlanarInvalidInput(), RgnNative.rgnPlanarInvalidSettings()};
        for (int index = 0; index < cases.length; ++index) {
            var values = cases[index];
            write(input, values[0], values[1], values[2]);
            output.fill((byte)127);
            int status = RgnNative.rgnSelectPlanarControlsDetailed(input, output);
            var reference =
                controls.select(values[0], values[1],
                                new PlanarControls.Settings(values[2], MINIMUM_PLANAR_FRACTION,
                                                            TIE_TOLERANCE, true));
            int expected = switch (reference.status()) {
                case READY -> RgnNative.rgnReady();
                case ABSENT -> RgnNative.rgnAbsent();
                case INVALID -> RgnNative.rgnInvalid();
                default -> throw new AssertionError(reference);
            };
            require(status == expected &&
                        RgnPlanarControlSelection.selection(output) == tags[index],
                    "native status and named wire tag");
            var axes = RgnPlanarControlSelection.axes(output);
            require(RgnPlanarControlAxes.longitudinal(axes) == reference.longitudinal() &&
                        RgnPlanarControlAxes.lateral(axes) == reference.lateral(),
                    "signed axes match JNI");
            require(GeometryWire.point(RgnPlanarControlSelection.forward(output))
                            .sameCoordinates(reference.frame().forward()) &&
                        GeometryWire.point(RgnPlanarControlSelection.right(output))
                            .sameCoordinates(reference.frame().right()),
                    "native frame matches JNI");
        }
    }

    private static void rejectedWire(MemorySegment input, MemorySegment output,
                                     MemorySegment empty) {
        for (int invalid = 0; invalid < 3; ++invalid) {
            write(input, X, X, Y);
            if (invalid == 1)
                RgnPlanarControlInput.reserved(input, 1);
            if (invalid == 2)
                RgnPlanarControlInput.diagonal(input, 2);
            output.fill((byte)127);
            var actual = invalid == 0 ? MemorySegment.NULL : input;
            require(RgnNative.rgnSelectPlanarControlsDetailed(actual, output) ==
                        RgnNative.rgnInvalid(),
                    "invalid wire");
            require(RgnPlanarControlSelection.selection(output) == RgnNative.rgnPlanarUnavailable(),
                    "wire rejection keeps the unavailable tag");
            require(output.mismatch(empty) == -1, "every output byte cleared on bad wire");
        }
        write(input, X, X, Y);
        require(RgnNative.rgnSelectPlanarControlsDetailed(input, MemorySegment.NULL) ==
                    RgnNative.rgnInvalid(),
                "null output");
    }

    public static void main(String[] args) throws Exception {
        require(args.length == 3 && args[1].equals("wire"), "JNI / wire / C");
        var controls = PlanarControls.load(Path.of(args[0]));
        FfmLibrary.load(Path.of(args[2]));
        try (var arena = Arena.ofConfined()) {
            var input = RgnPlanarControlInput.allocate(arena);
            var output = RgnPlanarControlSelection.allocate(arena);
            compare(controls, input, output);
            rejectedWire(input, output, RgnPlanarControlSelection.allocate(arena));
        }
        System.out.println("PASS detailed planar C / JNI parity and wire refusals");
    }
}
