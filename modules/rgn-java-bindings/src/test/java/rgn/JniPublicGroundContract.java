// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.internal.jni.geometry.ground.BoundGroundMesh;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.QueryContext;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.support.Revision;
import rgn.support.Status;

/** Public Ground values/operations using JNI; default factories await context cutover. */
public final class JniPublicGroundContract {
    private static final long BYTES = 1 << 20, WORK = 10000000;
    private static final Revision REVISION = new Revision(31, 1);
    private static final GroundMesh.Limits LIMITS =
        new GroundMesh.Limits(WORK, BYTES, 1 << 22, BYTES, 1024, BYTES);
    private static final GroundMesh.ImportLimits IMPORT =
        new GroundMesh.ImportLimits(WORK, BYTES, BYTES, 16, 16, 32, BYTES);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable value) {
            if (type.isInstance(value))
                return;
            throw value;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static GroundMesh.Topology topology() {
        var settings = new GroundMesh.Settings(.5, .25, 1, .2, .5, 1e-5, 45, 1.3F, 12, 0, 0, 6);
        return new GroundMesh.Topology(
            REVISION, new Vec3(0, 0, 0), Up.POSITIVE_Y, settings,
            List.of(new Vec3(0, 0, 0), new Vec3(0, 0, 8), new Vec3(8, 0, 8), new Vec3(8, 0, 0)),
            List.of(new GroundMesh.Polygon(0, 4, new Vec3(4, 0, 4))),
            List.of(new GroundMesh.Corner(0, OptionalLong.empty()),
                    new GroundMesh.Corner(1, OptionalLong.empty()),
                    new GroundMesh.Corner(2, OptionalLong.empty()),
                    new GroundMesh.Corner(3, OptionalLong.empty())));
    }
    private static GroundMesh imported() {
        var value = BoundGroundMesh.importTopology(topology(), IMPORT);
        require(value.report().status() == Status.READY, "real import " + value.report());
        return value.mesh().orElseThrow();
    }
    private static void topologyCase() {
        try (var mesh = imported()) {
            var facts = mesh.inspect(BYTES);
            require(facts.revision().equals(REVISION) && facts.vertices() == 4 &&
                        facts.polygons() == 1 && facts.corners() == 4,
                    "native public metadata");
            require(facts.statistics().retainedBytes() > 0 && facts.statistics().cellsX() == 0,
                    "import allocation statistics without rasterization");
            var page = mesh.vertices(0, new GroundMesh.PageLimits(4, WORK, BYTES));
            require(page.status() == Status.READY && page.values().equals(topology().vertices()),
                    "copied public vertex page");
            require(mesh.polygons(0, new GroundMesh.PageLimits(1, WORK, BYTES))
                        .values()
                        .equals(topology().polygons()),
                    "polygons");
            require(mesh.corners(0, new GroundMesh.PageLimits(4, WORK, BYTES))
                        .values()
                        .equals(topology().corners()),
                    "corners");
            expect(UnsupportedOperationException.class, () -> page.values().clear());
        }
        var input = NavigationContextContract.GROUND.mesh();
        try (
            var first = BoundGroundMesh.buildReusable(REVISION, input, LIMITS).mesh().orElseThrow();
            var second =
                BoundGroundMesh.buildReusing(REVISION, input, first, LIMITS).mesh().orElseThrow()) {
            require(second.inspect(BYTES).statistics().topologyReused(),
                    "actual native witness reused");
        }
    }
    private static void resources() {
        var controls = NativeGroundMesh.controls();
        long exact = controls.importBytes() + 4 * controls.vertexBytes() + controls.polygonBytes() +
                     4 * controls.cornerBytes();
        var tight = new GroundMesh.ImportLimits(WORK, BYTES, BYTES, 16, 16, 32, exact - 1);
        require(BoundGroundMesh.importTopology(topology(), tight).report().status() ==
                    Status.MEMORY_LIMIT,
                "one byte below footprint");
        var limits = new GroundMesh.ImportLimits(WORK, BYTES, BYTES, 16, 16, 32, exact);
        var built = BoundGroundMesh.importTopology(topology(), limits);
        require(built.report().wireBytes() == exact &&
                    built.report().transportControlBytes() == controls.peerBytes(),
                "actual controls/footprint");
        try (var mesh = built.mesh().orElseThrow()) {
            long page = controls.pageBytes() + 4 * controls.vertexBytes();
            require(
                mesh.vertices(0, new GroundMesh.PageLimits(4, WORK, page - 1)).values().isEmpty(),
                "no partial over-cap page");
            require(mesh.vertices(0, new GroundMesh.PageLimits(4, WORK, page)).values().size() == 4,
                    "exact page footprint");
            require(mesh.vertices(0, new GroundMesh.PageLimits(4, 0, page)).status() ==
                        Status.WORK_LIMIT,
                    "work not renewed");
            expect(GeometryException.class, () -> mesh.inspect(controls.infoBytes() - 1));
            require(mesh.inspect(controls.infoBytes()).vertices() == 4, "exact info footprint");
        }
        var refused =
            BoundGroundMesh.build(REVISION, NavigationContextContract.GROUND.mesh(),
                                  new GroundMesh.Limits(WORK, BYTES, 1 << 22, BYTES, 1024, 0));
        require(refused.report().status() == Status.MEMORY_LIMIT && refused.mesh().isEmpty(),
                "zero wire is never unlimited");
        var noWork = BoundGroundMesh.importTopology(
            topology(), new GroundMesh.ImportLimits(0, BYTES, BYTES, 16, 16, 32, BYTES));
        require(noWork.report().status() == Status.WORK_LIMIT && noWork.mesh().isEmpty(),
                "no implicit work growth");
    }
    private static void ownership() throws Exception {
        var mesh = imported();
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    mesh.inspect(0);
                } catch (Throwable value) {
                    failure.set(value);
                }
            })
            .join();
        require(failure.get() instanceof GeometryException refusal &&
                    refusal.status() == Status.WRONG_THREAD,
                "owner check before quota check");
        mesh.close();
        mesh.close();
        expect(IllegalStateException.class, () -> mesh.inspect(0));
        expect(IllegalStateException.class,
               () -> mesh.vertices(0, new GroundMesh.PageLimits(0, 0, 0)));
        expect(IllegalStateException.class, () -> ((BoundGroundMesh)mesh).nativeValue());
    }
    private static void contracts() {
        try (var mesh = imported()) {
            expect(IllegalArgumentException.class, () -> mesh.inspect(-1));
            expect(IllegalArgumentException.class,
                   () -> mesh.vertices(-1, new GroundMesh.PageLimits(1, WORK, BYTES)));
            var outside = mesh.vertices(5, new GroundMesh.PageLimits(1, WORK, BYTES));
            require(outside.status() == Status.INVALID && outside.values().isEmpty(),
                    "native invalid range");
            var empty = mesh.vertices(4, new GroundMesh.PageLimits(1, WORK, BYTES));
            require(empty.status() == Status.READY && empty.values().isEmpty(), "end range");
        }
        var data = topology();
        var bad =
            new GroundMesh.Topology(new Revision(0, 0), data.origin(), data.up(), data.settings(),
                                    data.vertices(), data.polygons(), data.corners());
        var refusal = BoundGroundMesh.importTopology(bad, IMPORT);
        require(refusal.report().status() == Status.INVALID && refusal.mesh().isEmpty(),
                "typed native import refusal");
    }
    private static void consumers() {
        var mesh = imported();
        var sampler = new JniGroundContract.Sampler() {
            boolean probes = true;
            @Override
            public Availability sample(GroundSampling.View view, long polygon, Vec3 point,
                                       GroundSampling.Sink states, QueryContext context) {
                if (probes) {
                    require(mesh.vertices(0, new GroundMesh.PageLimits(1, WORK, BYTES)).status() ==
                                Status.REENTRANT,
                            "public page refuses reentrance");
                    var refused = BoundGroundMesh.importTopology(topology(), IMPORT);
                    require(refused.report().status() == Status.REENTRANT,
                            "creation refuses reentrance");
                    try {
                        mesh.close();
                        throw new AssertionError("reentrant close");
                    } catch (GeometryException failure) {
                        require(failure.status() == Status.REENTRANT, "typed close refusal");
                    }
                }
                return super.sample(view, polygon, point, states, context);
            }
        };
        try (mesh; var context = JniGroundContract.context(
                       ((BoundGroundMesh)mesh).nativeValue(), sampler,
                       new NativeContext.GroundSetup(new GroundSource(100, 1, 64, BYTES), BYTES))) {
            var built = JniGroundContract.open(context);
            require(built.plan().isPresent(), "real physical plan " + built.report());
            try (var plan = built.plan().orElseThrow()) {
                require(plan.advance(1000).status() == Status.READY,
                        "outer plan survives refused reentrance");
                sampler.probes = false;
                mesh.close();
                var retained = JniGroundContract.open(context);
                require(retained.plan().isPresent(), "new plan after mesh facade closed");
                try (var captured = retained.plan().orElseThrow()) {
                    context.close();
                    require(captured.advance(1000).status() == Status.READY,
                            "native capture survives both facades");
                }
                require(plan.sequence().orElseThrow().phases() > 0 && sampler.offers > 0,
                        "body sampled and physically prepared");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "topology" -> topologyCase();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "contracts" -> contracts();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown public Ground category");
        }
        System.out.println("JNI public Ground " + args[1] + ": passed");
    }
}
