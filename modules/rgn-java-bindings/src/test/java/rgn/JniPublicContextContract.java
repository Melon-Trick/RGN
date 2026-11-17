// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.ground.GroundFrame;
import rgn.geometry.volume.VolumeGeometry;
import rgn.internal.jni.geometry.ground.BoundGroundMesh;
import rgn.internal.jni.geometry.volume.BoundVolume;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.internal.jni.navigation.context.BoundContext;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.State;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.source.MovementSource;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Entire context owner with actual builds, captures, public requests and physical plans. */
public final class JniPublicContextContract {
    private static final long BYTES = 1048576, WORK = 10000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), REQUEST = new Revision(17, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), SPEED = new Vec3(1, 0, 0);
    private static final NavigationContext.GeometryLimits GEOMETRY =
        new NavigationContext.GeometryLimits(4 * BYTES, BYTES, 1024);
    private static final NavigationContext.VolumeSource SOURCE =
        new NavigationContext.VolumeSource(BYTES, BYTES, 1000);
    private static final List<VolumeRequest.Variant> VARIANTS =
        List.of(new VolumeRequest.Variant(SPEED, 8));
    private static final NavigationContext.Volume VOLUME = new NavigationContext.Volume(
        WORLD,
        new VolumeRequest.Domain(ZERO, new Bounds(new Vec3(-4, -4, -4), new Vec3(4, 4, 4)), 2),
        VARIANTS, SOURCE, GEOMETRY);
    private static final NavigationContext.Limits LIMITS = limits(WORK, BYTES, BYTES);
    private static NavigationContext.Limits limits(long work, long input, long wire) {
        return new NavigationContext.Limits(16, 16, 16, BYTES, work, input, wire);
    }
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static NavigationContext.CreationException refused(Status expected,
                                                               Runnable operation) {
        try {
            operation.run();
        } catch (NavigationContext.CreationException error) {
            require(error.report().status() == expected,
                    "expected " + expected + ", got " + error.report());
            return error;
        }
        throw new AssertionError("Expected " + expected);
    }
    private static BoundContext volume(NavigationContext.Limits limits) {
        return BoundContext.volume(
            VOLUME,
            (bounds, work) -> new Classification(Status.READY, Region.FREE, 0), limits, null, null);
    }
    private static MovementCatalogue catalogue() {
        var description = JniModelOwnersContract.description(false);
        return BoundCatalogue
            .create(new Revision(90, 1),
                    List.of(new MovementCatalogue.Entry(
                                "z.good",
                                new MovementCatalogue.Declared(new Revision(4, 1), description),
                                new MovementCatalogue.Generation(.1, List.of(.25))),
                            new MovementCatalogue.Entry(
                                "a.other",
                                new MovementCatalogue.Declared(new Revision(3, 1), description),
                                new MovementCatalogue.Generation(.1, List.of(.25)))),
                    new MovementCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
            .catalogue()
            .orElseThrow();
    }
    private static BoundContext source(MovementSource host, NavigationContext.Limits limits) {
        try (var catalogue = catalogue()) {
            return BoundContext.source(
                new NavigationContext.Source(host, catalogue, 0, -1,
                                             new MovementSource.Limits(BYTES)),
                limits, null, null);
        }
    }
    private static GroundHost.Sample sample(int polygon, Vec3 point, long work) {
        return new GroundHost.Sample(Status.READY, new State(point, SPEED, OptionalLong.of(1), 8),
                                     1);
    }
    private static GroundMesh mesh(Vec3 origin, Up up) {
        return BoundGroundMesh
            .importTopology(JniGroundContract.topology(origin, up),
                            new GroundMesh.ImportLimits(WORK, BYTES, BYTES, 64, 64, 128, BYTES))
            .mesh()
            .orElseThrow();
    }
    private static void groundReady(BoundContext context) {
        groundReady(context, new GroundFrame(ZERO, Up.POSITIVE_Y));
    }
    private static void groundReady(BoundContext context, GroundFrame frame) {
        var built = JniGroundContract.open(context.nativeValue(), frame);
        try (var plan = built.plan().orElseThrow()) {
            var report = plan.report();
            for (int i = 0; report.status() == Status.PLANNING && i < 64; ++i)
                report = plan.advance(1024);
            require(report.status() == Status.READY, "physical Ground plan " + report);
        }
    }
    private static void composition() {
        try (var context = volume(LIMITS); var profile = JniContextContract.profile("rgn.astar");
             var request =
                 context.agent(BODY, new AgentPlanRequest.Limits(BYTES, BYTES, BYTES))
                     .usingProfile(profile)
                     .in(new AgentPlanRequest.World(
                         WORLD, ZERO,
                         (body, phase, bounds, available) -> new Validation(Status.READY, 0)))
                     .from(JniMovementSourceContract.state(0))
                     .goal(JniMovementSourceContract.state(2));
             var plan = request.open(REQUEST, WORK)) {
            context.close();
            request.close();
            profile.close();
            JniPublicPlanContract.ready(plan);
            require(plan.report().phases() > 0, "real Volume plan through context/request facade");
        }
        var setup = NavigationContextContract.GROUND;
        try (var context =
                 BoundContext.ground(setup, JniPublicContextContract::sample, LIMITS, null, null)) {
            require(context.report().geometryRetainedBytes() > 0, "new raster accounted");
            groundReady(context);
        }
        try (var geometry = mesh(ZERO, Up.POSITIVE_Y);
             var context = BoundContext.ground(
                 geometry, setup.source(), JniPublicContextContract::sample, LIMITS, null, null)) {
            geometry.close();
            require(context.report().geometryRetainedBytes() == 0, "inherited geometry excluded");
            groundReady(context);
        }
    }
    private static void contracts() {
        var original = new IllegalStateException("classifier cause");
        var error =
            refused(Status.CALLBACK_FAILURE, () -> BoundContext.volume(VOLUME, (bounds, work) -> {
                throw original;
            }, LIMITS, null, null));
        require(error.getCause() == original, "first classifier cause preserved");
        try (var context = source(new JniSessionContract.Host(), LIMITS)) {
            require(context.report().status() == Status.READY &&
                        context.report().transportControlBytes() > 0,
                    "source controls reported");
        }
        try (var search = BoundSearchRegistry
                              .create(new SearchRegistry.Limits(16, 4096, WORK, BYTES, BYTES, 16))
                              .registry()
                              .orElseThrow()) {
            try (var context =
                     BoundContext.volume(VOLUME,
                                         (bounds, work)
                                             -> new Classification(Status.READY, Region.FREE, 0),
                                         LIMITS, search, null)) {
                try {
                    search.close();
                    throw new AssertionError("Captured registry closed");
                } catch (SearchException expected) {
                    require(expected.status() == Status.AUTHORITY_UNRESOLVED,
                            "actual native registry capture");
                }
            }
        }
    }
    private static void refusesForeignRegistry() {
        var contract = SearchRegistry.class;
        var foreign = contract.cast(Proxy.newProxyInstance(contract.getClassLoader(),
            new Class<?>[]{contract}, (instance, method, arguments) -> {
                throw new AssertionError("Incompatible registry was called: " + method.getName());
            }));
        try (var unexpected = BoundContext.volume(VOLUME, (bounds, work) -> {
            throw new AssertionError("Incompatible registry reached the classifier");
        }, LIMITS, foreign, null)) {
            throw new AssertionError("Mixed backend accepted");
        } catch (IllegalArgumentException expected) {
            require("JNI registry owners required".equals(expected.getMessage()),
                    "registry must be rejected at the owner boundary");
        }
    }
    private static void ownership() throws Exception {
        try (var context = source(new JniSessionContract.Host(), LIMITS);
             var profile = JniMovementSourceContract.profile("rgn.astar");
             var request = context.agent(BODY, new AgentPlanRequest.Limits(BYTES, BYTES, BYTES))) {
            var error = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    context.report();
                } catch (Throwable value) {
                    error.set(value);
                }
            });
            thread.start();
            thread.join();
            require(error.get() instanceof WrongThreadException, "same owner-thread check");
            request.usingProfile(profile)
                .in(new AgentPlanRequest.World(
                    WORLD, ZERO,
                    (body, phase, bounds, available) -> new Validation(Status.READY, 0)))
                .from(JniMovementSourceContract.state(0))
                .goal(JniMovementSourceContract.state(2));
            context.close();
            try (var plan = request.open(REQUEST, WORK)) {
                JniPublicPlanContract.ready(plan);
            }
            try {
                context.report();
                throw new AssertionError("Closed context accepted");
            } catch (IllegalStateException expected) {
            }
        }
    }
    private static void resources() {
        long exact;
        try (var context = volume(LIMITS)) {
            exact = context.report().work();
        }
        try (var context = volume(limits(exact, BYTES, BYTES))) {
            require(context.report().work() == exact, "same cumulative build/capture work");
        }
        refused(Status.WORK_LIMIT, () -> volume(limits(exact - 1, BYTES, BYTES)));
        refused(Status.MEMORY_LIMIT, () -> volume(limits(WORK, 0, BYTES)));
        int[] classifications = {0};
        refused(Status.MEMORY_LIMIT, () -> BoundContext.volume(VOLUME, (bounds, work) -> {
            classifications[0]++;
            return new Classification(Status.READY, Region.FREE, 0);
        }, limits(WORK, BYTES, 0), null, null));
        require(classifications[0] == 0, "logical cap before callbacks");
        try (var geometry = BoundVolume
                                .build(VOLUME.revision(), VOLUME.domain(),
                                       (bounds, work)
                                           -> new Classification(Status.READY, Region.FREE, 0),
                                       new VolumeGeometry.Limits(WORK, BYTES, BYTES, 1024, BYTES))
                                .volume()
                                .orElseThrow()) {
            var controls = NativeContext.controls();
            long footprint = controls.volumeBytes() + controls.variantBytes();
            try (var context = BoundContext.volume(geometry, VARIANTS, SOURCE,
                                                   limits(WORK, controls.variantBytes(), footprint),
                                                   null, null)) {
                require(context.report().wireBytes() == footprint,
                        "actual logical descriptor footprint");
            }
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> BoundContext.volume(geometry, VARIANTS, SOURCE,
                                               limits(WORK, BYTES, footprint - 1), null, null));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> BoundContext.volume(geometry, VARIANTS, SOURCE,
                                               limits(WORK, controls.variantBytes() - 1, footprint),
                                               null, null));
        }
    }
    private static void consumers() {
        mixed();
        var host = new JniSessionContract.Host();
        try (var context = source(host, LIMITS);
             var profile = JniMovementSourceContract.repairProfile("rgn.dstarlite");
             var request = context.agent(BODY, new AgentPlanRequest.Limits(BYTES, BYTES, BYTES))) {
            var world = new AgentPlanRequest.World(
                WORLD, ZERO, (body, phase, bounds, available) -> new Validation(Status.READY, 0));
            request.usingProfile(profile)
                .in(world)
                .planning(world)
                .from(JniMovementSourceContract.state(0))
                .goal(JniMovementSourceContract.state(2));
            try (var session =
                     request.openSession(new AgentPlanRequest.SessionRevisions(
                                             new Revision(22, 1), new Revision(900, 1), REQUEST),
                                         WORK)) {
                context.close();
                request.close();
                profile.close();
                var report = session.report();
                for (int i = 0; report.plan().status() == Status.PLANNING && i < 64; ++i)
                    report = session.advance(1024);
                require(report.plan().status() == Status.READY,
                        "real D* Lite session through public context");
            }
        }
        int[] sampled = {0};
        boolean[] oversized = {false};
        var frame = new GroundFrame(new Vec3(10, 5, 2), Up.NEGATIVE_Z);
        var sampling = new GroundSamplingProvider() {
            public Acquisition acquire(long body, long work) {
                require(body == BODY, "full body ID in provider");
                return new Acquisition(Status.READY, WORLD, 1);
            }
            public Samples sample(long body, Revision policy, int polygon, Vec3 point,
                                  long capacity, long work) {
                sampled[0]++;
                require(policy.equals(WORLD) && capacity == 2,
                        "captured policy and conversion capacity");
                var local = frame.toLocal(point).orElseThrow();
                require(Math.abs(local.y()) < 1e-6 && point.z() == frame.origin().z(),
                        "host receives rotated/translated world coordinates");
                var state = new State(point, SPEED, OptionalLong.of(1), 8);
                return new Samples(Status.READY,
                                   oversized[0] ? List.of(state, state, state) : List.of(state), 1);
            }
        };
        try (var geometry = mesh(frame.origin(), frame.up())) {
            var input = new NavigationSourceComposition(
                Optional.of(new NavigationSourceComposition.Ground(
                    new NavigationSourceComposition.GroundResource(geometry),
                    new GroundSource(8, 2, 128, BYTES), sampling,
                    new GroundSamplingProvider.Limits(2, 2 * NativeContext.controls().stateBytes()),
                    List.of("host.motion"))),
                Optional.empty(), List.of(), List.of(), Domain.GROUND, Domain.GROUND,
                new NavigationSourceComposition.Limits(16, 16, 16, 4096, BYTES, BYTES));
            try (var context = BoundContext.composition(input, LIMITS, null, null)) {
                geometry.close();
                groundReady(context, frame);
                require(sampled[0] > 0, "real composed Ground sampling");
                oversized[0] = true;
                var rejected = JniGroundContract.open(context.nativeValue(), frame);
                var report = rejected.report();
                if (rejected.plan().isPresent()) {
                    try (var plan = rejected.plan().orElseThrow()) {
                        for (int i = 0; report.status() == Status.PLANNING && i < 64; ++i)
                            report = plan.advance(1024);
                    }
                }
                require(report.status() == Status.MEMORY_LIMIT,
                        "oversized host output never truncated or accepted");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> {
            contracts();
            refusesForeignRegistry();
        }
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI public context " + category + ": OK");
    }
    private static void mixed() {
        String link = "host.link\u0000é";
        var provider = new GroundSamplingProvider() {
            public Acquisition acquire(long body, long work) {
                return new Acquisition(Status.READY, WORLD, 1);
            }
            public Samples sample(long body, Revision policy, int polygon, Vec3 point,
                                  long capacity, long work) {
                return new Samples(Status.READY,
                                   List.of(new State(point, SPEED, OptionalLong.of(1), 8)), 1);
            }
        };
        try (var ground = mesh(ZERO, Up.POSITIVE_Y);
             var profile =
                 JniCompositionContract.profile(NativeProfile.Domains.GROUND_AND_VOLUME,
                                                List.of("host.surface", "host.space", link))) {
            var input = new NavigationSourceComposition(
                Optional.of(new NavigationSourceComposition.Ground(
                    new NavigationSourceComposition.GroundResource(ground),
                    new GroundSource(100, 1, 64, BYTES), provider,
                    new GroundSamplingProvider.Limits(2, BYTES), List.of("host.surface"))),
                Optional.of(new NavigationSourceComposition.Volume(
                    new NavigationSourceComposition.VolumeBuild(
                        WORLD, VOLUME.domain(), GEOMETRY,
                        (bounds, available) -> new Classification(Status.READY, Region.FREE, 0)),
                    VARIANTS, SOURCE, new Vec3(10, 5, 0), List.of("host.space"), Optional.empty())),
                List.of(
                    new NavigationSourceComposition.Port(
                        Domain.GROUND, new State(new Vec3(3, 0, 3), SPEED, OptionalLong.of(1), 8)),
                    new NavigationSourceComposition.Port(Domain.VOLUME,
                                                         JniMovementSourceContract.state(0))),
                List.of(new NavigationSourceComposition.Transfer(0, 1, link, 2)), Domain.GROUND,
                Domain.VOLUME,
                new NavigationSourceComposition.Limits(16, 16, 16, 4096, BYTES, BYTES));
            try (var context = BoundContext.composition(input, LIMITS, null, null);
                 var request =
                     context.agent(BODY, new AgentPlanRequest.Limits(BYTES, BYTES, BYTES))
                         .usingProfile(profile)
                         .in(new AgentPlanRequest.World(
                             WORLD, ZERO,
                             (body, phase, bounds, available) -> new Validation(Status.READY, 0)))
                         .from(Domain.GROUND,
                               new State(new Vec3(1, 0, 1), SPEED, OptionalLong.of(1), 8))
                         .goal(Domain.VOLUME, JniMovementSourceContract.state(2));
                 var plan = request.open(REQUEST, WORK)) {
                ground.close();
                profile.close();
                request.close();
                context.close();
                JniPublicPlanContract.ready(plan);
                require(plan.report().phases() == 3, "real Ground/link/Volume physical pipeline");
            }
        }
    }
}
