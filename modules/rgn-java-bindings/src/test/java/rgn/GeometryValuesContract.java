// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundFrame;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.ground.GroundMesh.Settings;
import rgn.geometry.volume.VolumeGeometry;
import rgn.motion.controls.PlanarControls;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.Revision;
import rgn.support.Status;

/** Native value semantics and an actual geometry -> planning -> receipt consumer. */
public final class GeometryValuesContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static void require(boolean condition, String detail) {
        if (!condition)
            throw new AssertionError(detail);
    }
    private static void vectors() {
        var a = new Vec3(3, 4, 0);
        var b = new Vec3(-2, 1, 7);
        require(a.finite() && a.length() == 5, "length/finite");
        require(a.unit().orElseThrow().sameCoordinates(new Vec3(.6, .8, 0)), "unit");
        require(ZERO.unit().isEmpty(), "no zero direction");
        require(a.add(b).equals(new Vec3(1, 5, 7)), "add");
        require(a.subtract(b).equals(new Vec3(5, 3, -7)), "subtract");
        require(a.multiply(2).equals(new Vec3(6, 8, 0)), "multiply");
        require(a.divide(2).equals(new Vec3(1.5, 2, 0)), "divide");
        require(a.dot(b) == -2 && a.cross(b).equals(new Vec3(28, -21, 11)), "dot/cross");
        var large = new Vec3(Double.MAX_VALUE, Double.MAX_VALUE, 0);
        require(Double.isInfinite(large.length()) && large.unit().orElseThrow().finite(),
                "scaled unit despite length overflow");
        require(new Vec3(Double.MIN_VALUE, 0, 0).unit().orElseThrow().equals(new Vec3(1, 0, 0)),
                "subnormal");
        var nan = new Vec3(Double.NaN, 0, 0);
        require(!nan.finite() && nan.unit().isEmpty() && !nan.sameCoordinates(nan),
                "NaN native semantics");
        require(nan.equals(new Vec3(Double.NaN, 0, 0)), "record NaN equality preserved");
        var signed = new Vec3(-0., 0, 0);
        require(!signed.equals(ZERO) && signed.sameCoordinates(ZERO),
                "record signed-zero equality preserved");
        require(Double.isInfinite(a.divide(0).x()) && Double.isNaN(ZERO.divide(0).x()),
                "native IEEE arithmetic");
        require(!new Vec3(Double.POSITIVE_INFINITY, 0, 0).finite(), "infinite predicate");
    }
    private static void bounds() {
        var a = Bounds.fromCorners(ZERO, new Vec3(2, 4, 6)).orElseThrow();
        require(a.center().equals(new Vec3(1, 2, 3)), "center");
        require(Bounds.fromCorners(ZERO, ZERO).isPresent(), "degenerate envelope");
        require(Bounds.fromCorners(new Vec3(2, 0, 0), ZERO).isEmpty(), "no reordered corners");
        require(Bounds.fromCorners(ZERO, new Vec3(Double.POSITIVE_INFINITY, 0, 0)).isEmpty(),
                "finite corners");
        require(a.classify(new Vec3(2, 4, 6)) == Bounds.PointRelation.INSIDE, "inclusive boundary");
        require(a.classify(new Vec3(3, 4, 6)) == Bounds.PointRelation.OUTSIDE, "outside");
        require(a.classify(new Vec3(Double.NaN, 0, 0)) == Bounds.PointRelation.INVALID,
                "invalid point relation");
        var touching = new Bounds(new Vec3(2, 1, 1), new Vec3(3, 2, 2));
        require(a.overlaps(touching) && a.merged(touching).maximum().equals(new Vec3(3, 4, 6)),
                "touching merge");
        require(!a.overlaps(new Bounds(new Vec3(3, 0, 0), new Vec3(4, 1, 1))), "separated");
        var triangle = new Triangle(new Vec3(-3, 1, 0), new Vec3(4, -2, 1), new Vec3(0, 0, 6));
        require(Bounds.fromTriangle(triangle).orElseThrow().equals(
                    new Bounds(new Vec3(-3, -2, 0), new Vec3(4, 1, 6))),
                "triangle envelope");
        require(Bounds.fromTriangle(new Triangle(ZERO, ZERO, new Vec3(Double.NaN, 0, 0))).isEmpty(),
                "invalid triangle");
        require(Double.isFinite(new Bounds(new Vec3(Double.MAX_VALUE / 2, 0, 0),
                                           new Vec3(Double.MAX_VALUE, 0, 0))
                                    .center()
                                    .x()),
                "overflow-safe native midpoint");
    }
    private static Settings settings(double[] v) {
        return new Settings(v[0], v[1], v[2], v[3], v[4], v[5], (float)v[6], (float)v[7], (int)v[8],
                            (int)v[9], (int)v[10], (int)v[11]);
    }
    private static void frames() {
        var expected =
            new Vec3[] {new Vec3(12, 19, 33), new Vec3(11, 22, 33), new Vec3(11, 17, 32),
                        new Vec3(8, 21, 33),  new Vec3(9, 18, 33),  new Vec3(11, 23, 28)};
        for (double shift : new double[] {0, 1e12}) {
            int index = 0;
            for (var up : Up.values()) {
                var frame = new GroundFrame(new Vec3(10 + shift, 20, 30), up);
                var local = new Vec3(1, 2, 3);
                var world = frame.toWorld(local).orElseThrow();
                var target = expected[index++];
                require(world.equals(new Vec3(target.x() + shift, target.y(), target.z())) &&
                            frame.toLocal(world).orElseThrow().equals(local),
                        "six native frames after translation " + up + " / " + shift);
            }
        }
        require(settings(new double[] {.5, .25, 1, .2, .5, 1e-5, 45, 1.3, 12, 0, 0, 6}).valid(),
                "ground settings");
        var invalid = new double[] {0, 0, 0, -1, -1, -1, 90, -1, -1, -1, -1, 2};
        for (int i = 0; i < invalid.length; ++i) {
            var values = new double[] {.5, .25, 1, .2, .5, 1e-5, 45, 1.3, 12, 0, 0, 6};
            values[i] = invalid[i];
            require(!settings(values).valid(), "ground setting field " + i);
        }
        var planar = new PlanarControls.Settings(new Vec3(0, 1, 0), .1, .01, true);
        require(planar.valid() && !new PlanarControls.Settings(ZERO, .1, .01, true).valid(),
                "planar validity");
        var frame = new PlanarControls.Frame(new Vec3(0, 0, 1), new Vec3(1, 0, 0));
        require(frame.direction(-1, 0).sameCoordinates(new Vec3(0, 0, -1)), "signed planar axes");
        require(frame.direction(0, 0).sameCoordinates(ZERO), "neutral direction");
        var diagonal = frame.direction(3, -4);
        require(Math.abs(diagonal.x() + 4 / Math.sqrt(2)) < 1e-14 &&
                    Math.abs(diagonal.z() - 3 / Math.sqrt(2)) < 1e-14,
                "arbitrary native integer axes");
    }
    private static void refused(Runnable action) {
        try {
            action.run();
            throw new AssertionError("Invalid bounds accepted");
        } catch (GeometryException error) {
            require(error.status() == Status.INVALID, "typed refusal");
        }
    }
    private static void contracts() throws InterruptedException {
        var invalid = new Bounds(new Vec3(1, 0, 0), ZERO);
        var valid = new Bounds(ZERO, new Vec3(1, 1, 1));
        refused(invalid::center);
        refused(() -> invalid.classify(ZERO));
        refused(() -> valid.overlaps(invalid));
        refused(() -> valid.merged(invalid));
        require(new GroundFrame(new Vec3(Double.POSITIVE_INFINITY, 0, 0), Up.POSITIVE_Y)
                    .toWorld(ZERO)
                    .isEmpty(),
                "nonfinite frame absence");
        var large = new GroundFrame(new Vec3(Double.MAX_VALUE, 0, 0), Up.POSITIVE_Y);
        require(large.toWorld(new Vec3(Double.MAX_VALUE, 0, 0)).isEmpty(),
                "frame overflow absence");
        require(large.toLocal(new Vec3(-Double.MAX_VALUE, 0, 0)).isEmpty(),
                "difference overflow absence");
        var failure = new AtomicReference<Throwable>();
        Runnable work = () -> {
            try {
                for (int i = 0; i < 16; ++i)
                    require(new Vec3(3, 4, 0).length() == 5 && valid.center().finite(),
                            "independent confined calls");
            } catch (Throwable error) {
                failure.compareAndSet(null, error);
            }
        };
        var first = new Thread(work);
        var second = new Thread(work);
        first.start();
        second.start();
        first.join();
        second.join();
        if (failure.get() != null)
            throw new AssertionError("parallel values", failure.get());
    }
    private static void consumers() {
        var input = NavigationContextContract.GROUND.mesh();
        var frame = new GroundFrame(input.origin(), input.up());
        var triangles = new ArrayList<Triangle>();
        Bounds envelope = null;
        for (var triangle : input.triangles()) {
            var prepared = new Triangle(
                frame.toWorld(frame.toLocal(triangle.a()).orElseThrow()).orElseThrow(),
                frame.toWorld(frame.toLocal(triangle.b()).orElseThrow()).orElseThrow(),
                frame.toWorld(frame.toLocal(triangle.c()).orElseThrow()).orElseThrow());
            triangles.add(prepared);
            var box = Bounds.fromTriangle(prepared).orElseThrow();
            envelope = envelope == null ? box : envelope.merged(box);
        }
        // Explicit host fixture margins; calculations use native services.
        var bounds = Bounds
                         .fromCorners(envelope.minimum().subtract(new Vec3(1, 1, 1)),
                                      envelope.maximum().add(new Vec3(1, 4, 1)))
                         .orElseThrow();
        require(bounds.equals(input.localBounds()) &&
                    bounds.classify(envelope.center()) == Bounds.PointRelation.INSIDE,
                "native preparation drives resource bounds");
        var meshInput = new GroundRequest.Mesh(
            triangles, frame.origin(), frame.up(), bounds, input.cellSize(), input.cellHeight(),
            input.bodyHeight(), input.bodyRadius(), input.climb(), input.inputError(),
            input.slopeDegrees(), input.contourErrorCells(), input.edgeLengthCells(),
            input.minimumRegionCells(), input.mergeRegionCells(), input.verticesPerPolygon());
        var built =
            GroundMesh.build(new Revision(7, 1), meshInput,
                             new GroundMesh.Limits(10000000, 4096, 1 << 22, 1 << 20, 1024, 65536));
        require(built.report().status() == Status.READY, "prepared native geometry built");
        var host = new NavigationContextContract.Host();
        try (var mesh = built.mesh().orElseThrow();
             var context =
                 NavigationContext.ground(mesh, NavigationContextContract.GROUND.source(), host,
                                          NavigationContextContract.LIMITS, null, null);
             var profile = NavigationContextContract.profile(false)) {
            mesh.close();
            GeometryResourceContract.consume(context, host, false, false, profile);
            GeometryResourceContract.consume(context, host, false, true, profile);
            require(host.samples > 0 && host.validations > 0,
                    "physical source and receipts exercised");
        }
        var domain = NavigationContextContract.VOLUME.domain();
        var volumeBounds = Bounds.fromCorners(domain.localBounds().minimum(),
                                              domain.localBounds().maximum()).orElseThrow();
        var volume = VolumeGeometry.build(
            new Revision(7, 1), new Domain(domain.origin(), volumeBounds, domain.maximumDepth()),
            (box, available) -> new VolumeHost.Classification(Status.READY, VolumeHost.Region.FREE, 1),
            new VolumeGeometry.Limits(100000, 1 << 20, 1 << 20, 1024, 65536));
        require(volume.report().status() == Status.READY, "volume built from native bounds");
        try (var geometry = volume.volume().orElseThrow()) {
            var cell = geometry.locate(volumeBounds.center(),
                                       new VolumeGeometry.QueryLimits(10000, 1 << 16, 65536));
            require(cell.report().status() == Status.READY &&
                        cell.cell().orElseThrow().region() == VolumeHost.Region.FREE,
                    "native bounds center locates a free volume cell");
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "vectors" -> vectors();
        case "bounds" -> bounds();
        case "frames" -> frames();
        case "contracts" -> contracts();
        case "consumers" -> consumers();
        default -> throw new AssertionError("Unknown geometry values category");
        }
        System.out.println("PASS geometry values Java " + category);
    }
}
