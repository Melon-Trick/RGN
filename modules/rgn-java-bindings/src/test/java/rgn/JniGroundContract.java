// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.ground.GroundFrame;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh.Corner;
import rgn.geometry.ground.GroundMesh.Detail;
import rgn.geometry.ground.GroundMesh.ImportIssue;
import rgn.geometry.ground.GroundMesh.Polygon;
import rgn.geometry.ground.GroundMesh.Settings;
import rgn.geometry.ground.GroundMesh.Topology;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.geometry.ground.NativeGroundMesh.ImportLimits;
import rgn.internal.jni.geometry.ground.NativeGroundMesh.Limits;
import rgn.internal.jni.geometry.ground.NativeGroundMesh.PageLimits;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.FactoryValues.Selection;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.State;
import rgn.movement.MovementDescription;
import rgn.movement.catalogue.MovementCatalogue.Generation;
import rgn.movement.MovementMetric;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Real native raster/import/source/sampler/plans, no C loans or test native factories. */
public final class JniGroundContract {
    private static final long BYTES = 1 << 20, WORK = 10000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision GEOMETRY = new Revision(31, 1), REQUEST = new Revision(17, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Limits BUILD = new Limits(WORK, BYTES, 1 << 22, BYTES, 1024, 16, BYTES);
    private static final ImportLimits IMPORT =
        new ImportLimits(WORK, BYTES, BYTES, 64, 64, 128, BYTES);
    private static final PageLimits PAGE = new PageLimits(1024, WORK);
    private static final NativeContext.Limits CONTEXT =
        new NativeContext.Limits(16, 16, 16, BYTES, BYTES, WORK, BYTES);
    private static final NativePlan.Limits PLAN = new NativePlan.Limits(WORK, BYTES, BYTES);
    private static final NativeContext.GroundSetup SOURCE =
        new NativeContext.GroundSetup(new GroundSource(100, 1, 64, BYTES), BYTES);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static Settings settings() {
        return new Settings(.5, .25, 1, .2, .5, 1e-5, 45, 1.3F, 12, 0, 0, 6);
    }
    static Topology topology(Vec3 origin, Up up) {
        return new Topology(GEOMETRY, origin, up, settings(),
                            new ArrayList<>(List.of(new Vec3(-0., 0, 0), new Vec3(0, 0, 8),
                                                    new Vec3(8, 0, 8), new Vec3(8, 0, 0))),
                            new ArrayList<>(List.of(new Polygon(0, 4, new Vec3(4, 0, 4)))),
                            new ArrayList<>(List.of(new Corner(0, OptionalLong.empty()),
                                                    new Corner(1, OptionalLong.empty()),
                                                    new Corner(2, OptionalLong.empty()),
                                                    new Corner(3, OptionalLong.empty()))));
    }
    static NativeGroundMesh imported() {
        var result = NativeGroundMesh.importTopology(topology(ZERO, Up.POSITIVE_Y), IMPORT);
        require(result.report().status() == Status.READY, "import " + result.report());
        return result.mesh().orElseThrow();
    }
    private static Mesh rasterInput() { return NavigationContextContract.GROUND.mesh(); }
    private static NativeGroundMesh built(boolean reusable) {
        var result =
            NativeGroundMesh.build(GEOMETRY, rasterInput(), BUILD, reusable, Optional.empty());
        require(result.report().status() == Status.READY, "raster " + result.report());
        return result.mesh().orElseThrow();
    }
    static class Sampler implements GroundSampling {
        Revision revision = new Revision(7, 2);
        QueryContext borrowed;
        GroundSampling.View borrowedView;
        GroundSampling.Mesh metadataCopy;
        Sink sink;
        MemorySegment scratch;
        RuntimeException error;
        boolean allocate, exhaustWork, exhaustMemory, multi = true;
        Availability outcome = Availability.READY;
        int calls, offers;
        @Override
        public Revision revision() {
            return revision;
        }
        @Override
        public Availability sample(GroundSampling.View view, long polygon, Vec3 local, Sink states,
                                   QueryContext context) {
            var mesh = view.inspect();
            calls++;
            require(mesh.revision().equals(GEOMETRY) && polygon >= 0 && polygon < mesh.polygons(),
                    "actual mesh metadata");
            require(local.finite() && mesh.frame().toWorld(local).isPresent(),
                    "pure frame inside callback");
            borrowed = context;
            borrowedView = view;
            metadataCopy = mesh;
            sink = states;
            if (error != null)
                throw error;
            if (exhaustWork) {
                context.consume(context.remainingWork() + 1);
                require(!states.offer(null), "exhausted sink refuses before decoding the state");
                return null;
            }
            if (exhaustMemory) {
                expect(IllegalStateException.class, () -> context.allocate(BYTES * 2, 8));
                return null;
            }
            if (allocate) {
                scratch = context.allocate(32, 8);
                scratch.set(ValueLayout.JAVA_LONG, 0, 31);
            }
            if (outcome != Availability.READY)
                return outcome;
            long before = context.remainingWork();
            var shape = view.polygon(polygon).value().orElseThrow();
            var corner = view.corner(shape.firstCorner()).value().orElseThrow();
            var vertex = view.vertex(corner.vertex()).value().orElseThrow();
            require(vertex.finite() && shape.cornerCount() >= 3 &&
                        context.remainingWork() == before - 3,
                    "actual callback-local topology under cumulative credits");
            long remaining = context.remainingWork();
            require(view.vertex(mesh.vertices()).status() == Status.INVALID &&
                        view.corner(-1).value().isEmpty() && context.remainingWork() == remaining,
                    "invalid callback indices never fabricate data or consume work");
            if (!states.offer(new State(mesh.frame().toWorld(local).orElseThrow(), VELOCITY,
                                        OptionalLong.of(1), 8)))
                return Availability.READY;
            offers++;
            if (multi) {
                if (!states.offer(new State(mesh.frame().toWorld(local).orElseThrow(),
                                            new Vec3(0, 0, 1), OptionalLong.of(1), 8)))
                    return Availability.READY;
                offers++;
            }
            return Availability.READY;
        }
    }
    static NativeContext context(NativeGroundMesh mesh, Sampler sampler,
                                 NativeContext.GroundSetup source) {
        try (var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow()) {
            var built = NativeContext.ground(mesh, sampler, source, registries, CONTEXT);
            require(built.report().status() == Status.READY, "context " + built.report());
            return built.context().orElseThrow();
        }
    }
    private static State state(double x, double z) {
        return new State(new Vec3(x, 0, z), VELOCITY, OptionalLong.of(1), 8);
    }
    static NativePlan.Build open(NativeContext context) {
        return open(context, new GroundFrame(ZERO, Up.POSITIVE_Y));
    }
    static NativePlan.Build open(NativeContext context, GroundFrame frame) {
        try (var profile = JniContextContract.profile(
                 "rgn.astar",
                 new MovementDescription(20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL,
                                         Contact.ENDPOINT_SUPPORT, EndpointSupport.REQUIRED,
                                         OptionalDouble.empty(), false, Optional.empty()));
             var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            request.usingProfile(profile)
                .in(new JniContextContract.World())
                .from(new State(frame.toWorld(new Vec3(1, 0, 1)).orElseThrow(), VELOCITY,
                                OptionalLong.of(1), 8))
                .goal(new State(frame.toWorld(new Vec3(3, 0, 3)).orElseThrow(), VELOCITY,
                                OptionalLong.of(1), 8));
            return request.open(REQUEST, PLAN);
        }
    }
    private static NativePlan ready(NativePlan.Build built) {
        require(built.report().status() == Status.READY, "Ground opening " + built.report());
        return built.plan().orElseThrow();
    }
    private static NativePlan.Report finish(NativePlan plan) {
        var result = plan.advance(1000);
        require(result.status() == Status.READY, "physical plan " + result);
        return result;
    }
    private static NativePlan.Report refusal(NativePlan.Build built) {
        if (built.plan().isPresent()) {
            try (var plan = built.plan().orElseThrow()) {
                return plan.advance(1000);
            }
        }
        return built.report();
    }
    private static void geometry() {
        try (var raster = built(false)) {
            var info = raster.inspect();
            require(info.raster().orElseThrow().detail() == Detail.BUILT &&
                        info.imported().isEmpty() && info.geometry().polygons() > 0 &&
                        info.geometry().frame().origin().equals(ZERO),
                    "raster metadata");
            var corners = raster.corners(0, PAGE).values();
            var vertices = raster.vertices(0, PAGE).values();
            for (var polygon : raster.polygons(0, PAGE).values()) {
                require(polygon.cornerCount() >= 3 &&
                            polygon.firstCorner() + polygon.cornerCount() <= corners.size(),
                        "polygon span");
            }
            for (var corner : corners)
                require(corner.vertex() < vertices.size(), "corner index");
        }
        for (var up : Up.values()) {
            var input = topology(new Vec3(1e12, -1e12, 1e12), up);
            try (var mesh = NativeGroundMesh.importTopology(input, IMPORT).mesh().orElseThrow()) {
                var info = mesh.inspect();
                require(info.geometry().frame().origin().equals(input.origin()) &&
                            info.geometry().frame().up() == up && info.raster().isEmpty() &&
                            info.imported().isPresent(),
                        "import frame/phase");
                var vertices = mesh.vertices(0, PAGE).values();
                for (int index = 0; index < vertices.size(); ++index) {
                    require(Double.doubleToRawLongBits(vertices.get(index).x()) ==
                                    Double.doubleToRawLongBits(input.vertices().get(index).x()) &&
                                vertices.get(index).y() == input.vertices().get(index).y() &&
                                vertices.get(index).z() == input.vertices().get(index).z(),
                            "exact local doubles");
                }
                input.vertices().set(0, new Vec3(99, 99, 99));
                require(mesh.vertices(0, PAGE).values().equals(vertices), "owned immutable input");
            }
        }
        try (var resident = built(true)) {
            var reused = NativeGroundMesh.build(new Revision(31, 2), rasterInput(), BUILD, true,
                                                Optional.of(resident));
            try (var mesh = reused.mesh().orElseThrow()) {
                require(reused.report().raster().orElseThrow().statistics().topologyReused() &&
                            mesh.inspect().geometry().revision().equals(new Revision(31, 2)),
                        "real topology reuse/new revision");
            }
        }
    }
    private static void contracts() {
        try (var mesh = imported()) {
            require(mesh.vertices(5, PAGE).status() == Status.INVALID &&
                        mesh.vertices(4, PAGE).values().isEmpty(),
                    "page range");
            require(mesh.vertices(0, new PageLimits(4, 3)).status() == Status.WORK_LIMIT &&
                        mesh.vertices(0, new PageLimits(4, 3)).values().isEmpty(),
                    "atomic page work refusal");
            require(mesh.vertices(0, new PageLimits(0, 0)).status() == Status.READY, "zero page");
            expect(IllegalArgumentException.class,
                   ()
                       -> NativeGroundMesh.build(GEOMETRY, rasterInput(), BUILD, false,
                                                 Optional.of(mesh)));
        }
        var input = topology(ZERO, Up.POSITIVE_Y);
        var invalid = new Topology(
            GEOMETRY, ZERO, Up.POSITIVE_Y, settings(), input.vertices(), input.polygons(),
            List.of(new Corner(9, OptionalLong.empty()), input.corners().get(1),
                    input.corners().get(2), input.corners().get(3)));
        var refused = NativeGroundMesh.importTopology(invalid, IMPORT);
        require(refused.report().status() == Status.INVALID && refused.mesh().isEmpty() &&
                    refused.report().imported().orElseThrow().issue() == ImportIssue.CORNER,
                "native invalid corner diagnostic");
        var huge =
            new Topology(GEOMETRY, ZERO, Up.POSITIVE_Y, settings(), input.vertices(),
                         input.polygons(), List.of(new Corner(0x100000000L, OptionalLong.empty())));
        require(NativeGroundMesh.importTopology(huge, IMPORT).report().status() == Status.INVALID,
                "no uint32 coercion");
        require(NativeGroundMesh
                        .build(new Revision(0, 1), rasterInput(), BUILD, false, Optional.empty())
                        .report()
                        .status() == Status.INVALID,
                "geometry source provenance");
        var bomb = new AbstractList<Triangle>() {
            @Override
            public int size() {
                return 1000;
            }
            @Override
            public Triangle get(int index) {
                throw new AssertionError("cap before producer");
            }
        };
        var m = rasterInput();
        var oversized =
            new Mesh(bomb, m.origin(), m.up(), m.localBounds(), m.cellSize(), m.cellHeight(),
                     m.bodyHeight(), m.bodyRadius(), m.climb(), m.inputError(), m.slopeDegrees(),
                     m.contourErrorCells(), m.edgeLengthCells(), m.minimumRegionCells(),
                     m.mergeRegionCells(), m.verticesPerPolygon());
        require(NativeGroundMesh.build(GEOMETRY, oversized, BUILD, false, Optional.empty())
                        .report()
                        .status() == Status.MEMORY_LIMIT,
                "triangle preflight");
    }
    private static void ownership() throws Exception {
        var mesh = imported();
        var sampler = new Sampler();
        sampler.allocate = true;
        var context = context(mesh, sampler, SOURCE);
        var copied = mesh.vertices(0, PAGE).values();
        var share = mesh.share(BYTES).mesh().orElseThrow();
        mesh.close();
        require(share.vertices(0, PAGE).values().equals(copied), "mesh share after source close");
        share.close();
        var control = context.callbackControlBytes();
        var transferred = context.share(BYTES).context().orElseThrow();
        context.close();
        require(transferred.callbackControlBytes() == control && control > 0,
                "sampler control inherited");
        var built = open(transferred);
        transferred.close();
        try (var plan = ready(built)) {
            finish(plan);
            require(sampler.calls > 0 && sampler.offers > sampler.calls, "multi-state callback");
            expect(IllegalStateException.class, () -> sampler.borrowed.remainingWork());
            expect(IllegalStateException.class, () -> sampler.borrowedView.vertex(0));
            expect(IllegalStateException.class, () -> sampler.borrowedView.inspect());
            require(sampler.metadataCopy.revision().equals(GEOMETRY),
                    "copied metadata survives borrowed view");
            expect(IllegalStateException.class, () -> sampler.sink.offer(state(1, 1)));
            expect(IllegalStateException.class,
                   () -> sampler.scratch.get(ValueLayout.JAVA_LONG, 0));
            AtomicReference<Throwable> failure = new AtomicReference<>();
            var wrong = Thread.ofPlatform().start(() -> {
                try {
                    plan.report();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            wrong.join();
            require(failure.get() instanceof WrongThreadException, "wrong thread");
        }
        AtomicReference<Throwable> failure = new AtomicReference<>();
        var virtual = Thread.ofVirtual().start(() -> {
            try (var source = imported(); var captured = context(source, new Sampler(), SOURCE)) {
                Thread.sleep(1);
                try (var plan = ready(open(captured))) {
                    finish(plan);
                }
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        virtual.join();
        require(failure.get() == null, "virtual callback owner " + failure.get());
    }
    private static void resources() {
        var baseline =
            NativeGroundMesh.build(GEOMETRY, rasterInput(), BUILD, false, Optional.empty());
        var report = baseline.report();
        var stats = report.raster().orElseThrow().statistics();
        try (var mesh = baseline.mesh().orElseThrow()) {
            var exact = new Limits(report.work(), report.conversionPeakBytes(),
                                   stats.peakTemporaryBytes(), stats.peakRetainedBytes(),
                                   (long)stats.cellsX() * stats.cellsZ(), 2, report.handleBytes());
            try (var admitted =
                     NativeGroundMesh.build(GEOMETRY, rasterInput(), exact, false, Optional.empty())
                         .mesh()
                         .orElseThrow()) {
                require(admitted.inspect().raster().orElseThrow().statistics().equals(stats),
                        "exact raster limits");
            }
            for (var limit : List.of(new Limits(report.work() - 1, BYTES, BUILD.temporaryBytes(),
                                                BYTES, 1024, 16, BYTES),
                                     new Limits(WORK, report.conversionPeakBytes() - 1,
                                                BUILD.temporaryBytes(), BYTES, 1024, 16, BYTES),
                                     new Limits(WORK, BYTES, stats.peakTemporaryBytes() - 1, BYTES,
                                                1024, 16, BYTES),
                                     new Limits(WORK, BYTES, BUILD.temporaryBytes(),
                                                stats.peakRetainedBytes() - 1, 1024, 16, BYTES),
                                     new Limits(WORK, BYTES, BUILD.temporaryBytes(), BYTES,
                                                exact.cells() - 1, 16, BYTES),
                                     new Limits(WORK, BYTES, BUILD.temporaryBytes(), BYTES, 1024,
                                                16, report.handleBytes() - 1)))
                require(
                    NativeGroundMesh.build(GEOMETRY, rasterInput(), limit, false, Optional.empty())
                        .mesh()
                        .isEmpty(),
                    "reduced raster cap");
            require(mesh.share(report.handleBytes() - 1).mesh().isEmpty(), "share peer cap");
        }
        var imported = NativeGroundMesh.importTopology(topology(ZERO, Up.POSITIVE_Y), IMPORT);
        var info = imported.report();
        var memory = info.imported().orElseThrow().statistics();
        try (var mesh = imported.mesh().orElseThrow()) {
            var exact = new ImportLimits(info.work(), info.conversionPeakBytes(),
                                         memory.peakRetainedBytes(), 4, 1, 4, info.handleBytes());
            try (var admitted =
                     NativeGroundMesh.importTopology(topology(ZERO, Up.POSITIVE_Y), exact)
                         .mesh()
                         .orElseThrow()) {
                require(admitted.vertices(0, new PageLimits(4, 4)).work() == 4,
                        "exact import/page caps");
            }
            require(
                NativeGroundMesh
                    .importTopology(topology(ZERO, Up.POSITIVE_Y),
                                    new ImportLimits(info.work() - 1, BYTES, BYTES, 4, 1, 4, BYTES))
                    .mesh()
                    .isEmpty(),
                "import work cap");
            require(NativeGroundMesh
                        .importTopology(topology(ZERO, Up.POSITIVE_Y),
                                        new ImportLimits(WORK, info.conversionPeakBytes() - 1,
                                                         BYTES, 4, 1, 4, BYTES))
                        .mesh()
                        .isEmpty(),
                    "import conversion cap");
            var constrained = new Sampler();
            try (var context = context(
                     mesh, constrained,
                     new NativeContext.GroundSetup(new GroundSource(100, 1, 64, 500), BYTES))) {
                var result = refusal(open(context));
                require(result.status() == Status.MEMORY_LIMIT && result.failure().isEmpty() &&
                            constrained.calls > 0,
                        "native sink growth refusal remains native, not a Java OOME: " + result);
            }
            var sampler = new Sampler();
            try (var context = context(mesh, sampler, SOURCE);
                 var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow()) {
                long control = context.callbackControlBytes();
                var refused = NativeContext.ground(
                    mesh, sampler, new NativeContext.GroundSetup(SOURCE.source(), control - 1),
                    registries, CONTEXT);
                require(refused.report().status() == Status.MEMORY_LIMIT && sampler.calls == 0,
                        "sampler control preflight");
            }
        }
    }
    private static void modelReach() {
        var anchorsOnly = new Sampler() {
            @Override
            public Availability sample(GroundSampling.View view, long polygon, Vec3 point,
                                       Sink states, QueryContext context) {
                return Availability.READY;
            }
        };
        var spec = new MovementDescription(20, 100, 2.3, 1, 1, 0, 0, MovementMetric.SPATIAL,
            Contact.ENDPOINT_SUPPORT, EndpointSupport.REQUIRED, OptionalDouble.empty(),
            false, Optional.empty());
        var times = List.of(1.0);
        try (var mesh = imported(); var source = context(mesh, anchorsOnly, SOURCE)) {
            for (var generation : List.of(Generation.automatic(times), new Generation(2, times),
                                          new Generation(2.3, times))) {
                try (var profile = JniContextContract.profile("rgn.astar", spec, Optional.empty(), generation);
                     var request = source.agent(BODY, BYTES).request().orElseThrow()) {
                    var world = new JniContextContract.World();
                    request.usingProfile(profile).in(world)
                        .from(new State(new Vec3(1, 0, 1), ZERO, OptionalLong.of(1), 0))
                        .goal(new State(new Vec3(1 + 2.09, 0, 1), ZERO, OptionalLong.of(1), 0));
                    try (var plan = ready(request.open(REQUEST, PLAN))) {
                        var result = plan.advance(1000);
                        if (generation.maximumDistance() == 2)
                            require(result.status() == Status.NO_PATH && world.validates == 0,
                                    "narrow generation cap " + result);
                        else
                            require(result.status() == Status.READY && world.validates > 0 &&
                                        plan.sequence().orElseThrow().phases() == 1,
                                    "2.09 movement must reach physical validation " + result);
                    }
                }
            }
        }
    }

    private static void consumers() {
        modelReach();
        standaloneGround();
        try (var mesh = imported()) {
            var ordinary = new Sampler();
            try (var context = context(mesh, ordinary, SOURCE); var plan = ready(open(context))) {
                finish(plan);
                require(plan.sequence().orElseThrow().phases() > 0, "real Ground sequence");
            }
            for (var axis : Up.values()) {
                var topology = topology(new Vec3(1e12, -1e12, 1e12), axis);
                try (var framedMesh =
                         NativeGroundMesh.importTopology(topology, IMPORT).mesh().orElseThrow();
                     var context = context(framedMesh, new Sampler(), SOURCE)) {
                    var frame = framedMesh.inspect().geometry().frame();
                    try (var plan = ready(open(context, frame))) {
                        finish(plan);
                        require(plan.sequence().orElseThrow().initial().position().equals(
                                    frame.toWorld(new Vec3(1, 0, 1)).orElseThrow()) &&
                                    plan.sequence().orElseThrow().terminal().position().equals(
                                        frame.toWorld(new Vec3(3, 0, 3)).orElseThrow()),
                                "physical world frame " + axis);
                    }
                }
            }
            var backpressure = new Sampler() {
                @Override
                public Availability sample(GroundSampling.View view, long polygon, Vec3 local,
                                           Sink sink, QueryContext context) {
                    var geometry = view.inspect();
                    calls++;
                    var state = new State(geometry.frame().toWorld(local).orElseThrow(), VELOCITY,
                                          OptionalLong.of(1), 8);
                    require(!sink.offer(state), "bounded native state sink refuses");
                    long remaining = context.remainingWork();
                    require(!sink.offer(state) && context.remainingWork() == remaining,
                            "ignored backpressure never produces or debits another state");
                    return Availability.READY;
                }
            };
            try (var context = context(
                     mesh, backpressure,
                     new NativeContext.GroundSetup(new GroundSource(100, 1, 2, BYTES), BYTES))) {
                var result = refusal(open(context));
                require(result.status() == Status.MEMORY_LIMIT && backpressure.calls == 1,
                        "native state limit preserved");
            }
            var lookupExhaustion = new Sampler() {
                @Override
                public Availability sample(GroundSampling.View view, long polygon, Vec3 local,
                                           Sink sink, QueryContext context) {
                    require(context.consume(context.remainingWork()), "reserve remaining grant");
                    var lookup = view.vertex(0);
                    require(lookup.status() == Status.WORK_LIMIT && lookup.value().isEmpty(),
                            "lookup has no replacement grant");
                    return Availability.READY;
                }
            };
            try (var context = context(mesh, lookupExhaustion, SOURCE)) {
                require(refusal(open(context)).status() == Status.WORK_LIMIT,
                        "ignored lookup refusal remains latched");
            }
            var unsupportedState = new Sampler() {
                @Override
                public Availability sample(GroundSampling.View view, long polygon, Vec3 local,
                                           Sink sink, QueryContext context) {
                    var geometry = view.inspect();
                    sink.offer(new State(geometry.frame().toWorld(local).orElseThrow(), VELOCITY,
                                         OptionalLong.empty(), 8));
                    return Availability.READY;
                }
            };
            try (var context = context(mesh, unsupportedState, SOURCE)) {
                require(refusal(open(context)).status() == Status.INVALID,
                        "support-free state is not Ground");
            }
            for (int kind = 0; kind < 4; ++kind) {
                var sampler = new Sampler();
                if (kind == 0)
                    sampler.error = new IllegalArgumentException("original Ground cause");
                if (kind == 1)
                    sampler.exhaustWork = true;
                if (kind == 2)
                    sampler.exhaustMemory = true;
                if (kind == 3)
                    sampler.outcome = Availability.MISSING_DATA;
                try (var context = context(mesh, sampler, SOURCE)) {
                    var result = refusal(open(context));
                    require(result.status() == switch (kind) {
                        case 0 -> Status.CALLBACK_FAILURE;
                        case 1 -> Status.WORK_LIMIT;
                        case 2 -> Status.MEMORY_LIMIT;
                        default -> Status.MISSING_DATA;
                    }, "Ground callback refusal " + kind + ": " + result);
                    if (kind == 0)
                        require(result.failure().orElseThrow() == sampler.error,
                                "same first cause");
                    else
                        require(result.failure().isEmpty(),
                                "technical/native refusal is not fake host cause");
                }
            }
            var sampler = new Sampler();
            try (var context = context(mesh, sampler, SOURCE); var plan = ready(open(context))) {
                sampler.revision = new Revision(7, 3);
                require(plan.advance(1000).status() == Status.STALE,
                        "sampler revision invalidates prepared source");
            }
            var reentrant = new Sampler() {
                @Override
                public Availability sample(GroundSampling.View view, long polygon, Vec3 local,
                                           Sink sink, QueryContext context) {
                    var geometry = view.inspect();
                    mesh.inspect();
                    return Availability.READY;
                }
            };
            try (var context = context(mesh, reentrant, SOURCE)) {
                var result = refusal(open(context));
                require(result.status() == Status.CALLBACK_FAILURE &&
                            result.failure().orElseThrow() instanceof IllegalStateException,
                        "cross-owner reentry rejected");
            }
        }
        try (var raster = built(false); var context = context(raster, new Sampler(), SOURCE);
             var plan = ready(open(context))) {
            finish(plan);
        }
    }
    private static void standaloneGround() {
        var sampler = new Sampler();
        var world = new JniContextContract.World();
        var prepared = JniContextContract.standaloneConfiguration(false);
        try (var configuration = prepared.configuration().orElseThrow();
             var model = JniContextContract.standaloneModel(
                 new Revision(Long.MIN_VALUE + 3, 9),
                 new MovementDescription(20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL,
                                         Contact.ENDPOINT_SUPPORT, EndpointSupport.REQUIRED,
                                         OptionalDouble.empty(), false, Optional.empty()));
             var mesh = imported()) {
            var standalone = new NativeContext.Standalone(
                configuration, List.of(new NativeContext.Choice(model, 100, 2)));
            var built = NativeContext.ground(mesh, sampler, SOURCE,
                                             new Selection(Optional.empty(), Optional.empty()),
                                             CONTEXT, standalone);
            require(built.report().status() == Status.READY &&
                        built.report().statistics().choices() == 1 &&
                        built.report().statistics().durations() == 1,
                    "standalone Ground capture " + built.report());
            try (var context = built.context().orElseThrow();
                 var request = context.agent(BODY, BYTES).request().orElseThrow()) {
                model.close();
                mesh.close();
                configuration.close();
                request.in(world).from(state(1, 1)).goal(state(3, 3));
                try (
                    var plan = ready(request.open(
                        REQUEST, new NativePlan.Limits(WORK, BYTES, BYTES,
                                                       prepared.work() + built.report().work())))) {
                    finish(plan);
                    require(sampler.calls > 0 && world.validates > 0 &&
                                plan.sequence().orElseThrow().phases() > 0,
                            "standalone Dijkstra Ground plan through the captured owners");
                }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "geometry" -> geometry();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown Ground category");
        }
        System.out.println("JNI Ground " + category + ": passed");
    }
}
