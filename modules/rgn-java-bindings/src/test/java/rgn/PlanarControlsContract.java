// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.motion.controls.PlanarControls;
import rgn.motion.controls.PlanarControls.Detail;
import rgn.motion.controls.PlanarDrive.Gate;
import rgn.support.Status;

/** Complete native selection, including its basis and algorithm/transport diagnostics. */
public final class PlanarControlsContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), X = new Vec3(1, 0, 0),
                              Y = new Vec3(0, 1, 0), Z = new Vec3(0, 0, 1);
    private PlanarControlsContract() {}
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    private static PlanarControls.Settings settings(Vec3 up, boolean diagonal) {
        return new PlanarControls.Settings(up, .01, 1e-12, diagonal);
    }
    private static void close(Vec3 actual, Vec3 expected) {
        require(Math.abs(actual.x() - expected.x()) < 1e-12 &&
                    Math.abs(actual.y() - expected.y()) < 1e-12 &&
                    Math.abs(actual.z() - expected.z()) < 1e-12,
                "basis vector " + actual + " expected " + expected);
    }
    private static void frames(PlanarControls controls) {
        Vec3[][] cases = {{Y, X, Z},
                          {Z, X, new Vec3(0, -1, 0)},
                          {X, Y, new Vec3(0, 0, -1)},
                          {new Vec3(0, 2, 0), new Vec3(0, 0, -1), X}};
        for (var values : cases) {
            var up = values[0];
            var forward = values[1];
            var right = values[2];
            var desired =
                new Vec3(forward.x() + right.x(), forward.y() + right.y(), forward.z() + right.z());
            var result = controls.select(desired, forward, settings(up, true));
            require(result.status() == Status.READY && result.detail() == Detail.READY &&
                        result.longitudinal() == 1 && result.lateral() == 1,
                    "diagonal selection");
            close(result.frame().forward(), forward);
            close(result.frame().right(), right);
            var axial = controls.select(desired, forward, settings(up, false));
            require(axial.longitudinal() == 1 && axial.lateral() == 0, "native axial tie order");
            close(axial.frame().forward(), forward);
            close(axial.frame().right(), right);
            var backward = controls.select(new Vec3(-forward.x(), -forward.y(), -forward.z()),
                                           forward, settings(up, true));
            require(backward.longitudinal() == -1 && backward.lateral() == 0,
                    "backward without changing basis");
            close(backward.frame().forward(), forward);
        }
        var tilted = controls.select(new Vec3(1, 0, 1), new Vec3(1, 2, 0), settings(Y, true));
        require(tilted.status() == Status.READY && tilted.detail() == Detail.READY &&
                    tilted.longitudinal() == 1 && tilted.lateral() == 1,
                "tilting the view keeps the diagonal on the movement plane");
        close(tilted.frame().forward(), X);
        close(tilted.frame().right(), Z);
    }
    private static void result(PlanarControls.Selection result, Status status, Detail detail) {
        require(result.status() == status && result.detail() == detail,
                "precise native detail " + result);
        require(result.longitudinal() == 0 && result.lateral() == 0,
                "no movement axes on refusal/neutral");
        close(result.frame().forward(), ZERO);
        close(result.frame().right(), ZERO);
    }
    private static void diagnostics(PlanarControls controls) {
        var valid = settings(Y, true);
        result(controls.select(X, Y, valid), Status.INVALID, Detail.INVALID_VIEW);
        result(controls.select(new Vec3(Double.NaN, 0, 0), X, valid), Status.INVALID,
               Detail.INVALID_INPUT);
        result(controls.select(X, X, settings(ZERO, true)), Status.INVALID,
               Detail.INVALID_SETTINGS);
        result(controls.select(ZERO, X, valid), Status.ABSENT, Detail.NEUTRAL);
        result(controls.select(Y, X, valid), Status.ABSENT, Detail.NEUTRAL);
        result(controls.select(new Vec3(Double.NaN, 0, 0), Y, settings(ZERO, true)), Status.INVALID,
               Detail.INVALID_SETTINGS);
        result(controls.select(new Vec3(Double.NaN, 0, 0), Y, valid), Status.INVALID,
               Detail.INVALID_VIEW);
        var mostlyVertical = new Vec3(1, 100, 0);
        result(controls.select(mostlyVertical, X, new PlanarControls.Settings(Y, .9, 0, true)),
               Status.ABSENT, Detail.NEUTRAL);
        require(controls.select(mostlyVertical, X, new PlanarControls.Settings(Y, .001, 0, true))
                        .detail() == Detail.READY,
                "public projection threshold controls native selection");
        result(controls.select(X, X, new PlanarControls.Settings(Y, .01, Double.NaN, true)),
               Status.INVALID, Detail.INVALID_SETTINGS);
    }
    private static void measure(PlanarControls controls, boolean drive) {
        var layout = settings(Y, true);
        var desired = new Vec3(1, 0, .42);
        var settings = PlanarDriveCases.policy(false);
        var input = PlanarDriveCases.sample(desired, Gate.ACTIVE, Optional.empty());
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        long id = Thread.currentThread().threadId();
        int checksum = 0;
        for (int batch = -20; batch < 100; ++batch) {
            long bytes = bean.getThreadAllocatedBytes(id), cpu = bean.getCurrentThreadCpuTime();
            long start = System.nanoTime();
            for (int i = 0; i < 1_000; ++i)
                checksum += drive
                    ? (int)controls.drive(settings, input).command().orElseThrow().axes().longitudinal()
                    : controls.select(desired, X, layout).longitudinal();
            long elapsed = System.nanoTime() - start;
            cpu = bean.getCurrentThreadCpuTime() - cpu;
            bytes = bean.getThreadAllocatedBytes(id) - bytes;
            if (batch >= 0)
                System.out.println("sample " + elapsed + " " + cpu + " " + bytes);
        }
        require(checksum == 120_000, "projection benchmark checksum");
    }

    public static void main(String[] args) throws Exception {
        require(args.length == 2 || args.length == 3, "library/[package JAR/]category");
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        var controls = PlanarControls.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "frames" -> frames(controls);
        case "diagnostics" -> diagnostics(controls);
        case "measure", "drive-measure" -> measure(controls, category.equals("drive-measure"));
        case "feedback" -> PlanarDriveCases.feedback(controls);
        case "limits" -> PlanarDriveCases.limits(controls);
        case "safety" -> PlanarDriveCases.safety(controls);
        case "tracking" -> PlanarDriveCases.tracking(controls);
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS complete planar controls " + category);
    }
}
