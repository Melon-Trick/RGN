// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.Set;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.BoundContext;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.navigation.profile.BoundProfile;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.BoundChoices;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Whole public profile operations consume the captured native contexts/owners. */
public final class JniProfileFacadeContract {
    private static final long BYTES = 1048576, WORK = 10000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), REQUEST = new Revision(17, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), SPEED = new Vec3(1, 0, 0);
    private static final GroundSource GROUND_SOURCE = new GroundSource(100, 1, 128, BYTES);
    private static final SessionRevisions REVISIONS =
        new SessionRevisions(new Revision(22, 1), new Revision(900, 1));
    private static final MovementDescription GROUND_MODEL = new MovementDescription(
        20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
        EndpointSupport.REQUIRED, OptionalDouble.empty(), false, Optional.empty());
    private static final NativeProfile.RepairSelection REPAIR =
        new NativeProfile.RepairSelection("rgn.dstarlite", BYTES, 64, new Revision(25, 1));
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static State ground(double x, double z) {
        return new State(new Vec3(x, 0, z), SPEED, OptionalLong.of(1), 8);
    }
    private static State air(double x) {
        return new State(new Vec3(x, 0, 0), SPEED, OptionalLong.empty(), 8);
    }
    static GroundRequest.Attempt groundAttempt() {
        return new GroundRequest.Attempt(WORLD, REQUEST, BODY,
                                         NavigationContextContract.GROUND.mesh(), ZERO,
                                         ground(1, 1), ground(3, 3));
    }
    static GroundRequest.AttemptLimits groundLimits(long work, long input) {
        return new GroundRequest.AttemptLimits(work, input, 4 * BYTES, BYTES, 1024);
    }
    static VolumeRequest.Attempt volumeAttempt(long work) { return volumeAttempt(work, BYTES); }
    private static VolumeRequest.Attempt volumeAttempt(long work, long inputBytes) {
        return new VolumeRequest.Attempt(
            WORLD, REQUEST, BODY,
            new VolumeRequest.Domain(ZERO, new Bounds(new Vec3(-4, -4, -4), new Vec3(4, 4, 4)), 2),
            ZERO, air(0), air(2), List.of(new VolumeRequest.Variant(SPEED, 8)),
            new VolumeRequest.AttemptLimits(work, inputBytes, BYTES, BYTES, 1024, BYTES, BYTES,
                                            1000));
    }
    private static BoundProfile groundProfile(boolean repair) {
        return BoundProfile.adopt(JniContextContract.profile(
            "rgn.astar", GROUND_MODEL, repair ? Optional.of(REPAIR) : Optional.empty()));
    }
    private static BoundProfile volumeProfile(boolean repair) {
        return BoundProfile.adopt(
            JniContextContract.profile("rgn.astar", JniModelOwnersContract.description(false),
                                       repair ? Optional.of(REPAIR) : Optional.empty()));
    }
    static final class Host implements GroundHost, VolumeHost, MovementValidator.WithTrajectory {
        long samples, classifications, validations;
        RuntimeException error;
        Runnable nested;
        Status validation = Status.READY;
        boolean sampleTrajectory;
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds,
                                   MovementTrajectory trajectory, long work) {
            if (sampleTrajectory)
                require(trajectory.sample(phase.duration() / 2).status() == Status.READY,
                        "actual world-aware trajectory sample");
            return validate(body, phase, bounds, work);
        }
        @Override
        public GroundHost.Sample sample(int polygon, Vec3 point, long work) {
            samples++;
            return new GroundHost.Sample(Status.READY,
                                         new State(point, SPEED, OptionalLong.of(1), 8), 1);
        }
        @Override
        public Classification classify(Bounds bounds, long work) {
            classifications++;
            return new Classification(Status.READY, Region.FREE, 0);
        }
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long work) {
            require(body == BODY, "actual body through public profile");
            validations++;
            if (error != null)
                throw error;
            if (nested != null)
                nested.run();
            return new Validation(validation, 1);
        }
    }
    static NavigationPlan.Report finish(NavigationPlan plan) {
        var report = plan.report();
        for (int i = 0; report.status() == Status.PLANNING && i < 64; ++i)
            report = plan.advance(1024);
        return report;
    }
    static NavigationSession.Report finish(NavigationSession session) {
        var report = session.report();
        for (int i = 0; report.plan().status() == Status.PLANNING && i < 64; ++i)
            report = session.advance(1024);
        return report;
    }
    private static NavigationPlan.Report refused(Status expected, Runnable operation) {
        try {
            operation.run();
        } catch (PlanningException failed) {
            require(failed.report().status() == expected,
                    "expected " + expected + ", got " + failed.report());
            return failed.report();
        }
        throw new AssertionError("Expected " + expected);
    }
    private static void composition() {
        var host = new Host();
        try (var profile = groundProfile(false);
             var plan =
                 profile.openGround(groundAttempt(), GROUND_SOURCE, groundLimits(WORK, BYTES), host,
                                    (body, state, work) -> new Validation(Status.READY, 2))) {
            profile.close();
            require(finish(plan).status() == Status.READY && host.samples > 0 &&
                        host.validations > 0,
                    "whole public Ground profile");
        }
        try (var profile = volumeProfile(false);
             var plan = profile.openVolume(volumeAttempt(WORK), host)) {
            profile.close();
            require(finish(plan).status() == Status.READY && host.classifications > 0,
                    "whole public Volume profile");
        }
        for (boolean ground : List.of(true, false)) {
            try (var profile = ground ? groundProfile(true) : volumeProfile(true);
                 var session = ground ? profile.openGroundSession(groundAttempt(), GROUND_SOURCE,
                                                                  groundLimits(WORK, BYTES),
                                                                  REVISIONS, host, host)
                                      : profile.openVolumeSession(volumeAttempt(WORK), REVISIONS,
                                                                  host, host)) {
                profile.close();
                var report = finish(session);
                require(report.plan().status() == Status.READY &&
                            session.canonicalRange().isPresent() == ground,
                        "whole revisable public profile " + ground + " " + report +
                            " range=" + session.canonicalRange());
            }
        }
    }
    private static void contracts() {
        sessionRefusals();
        orientationRefusals();
        var host = new Host();
        try (var profile = groundProfile(true)) {
            require(profile.routingDomains().equals(Set.of(Domain.GROUND, Domain.VOLUME)) &&
                        profile.setupWork() > 0,
                    "fixed metadata from actual native profile");
            require(profile.repairChoice().orElseThrow().revision().equals(REPAIR.revision()),
                    "real repair lineage");
            require(profile.movementConfiguration().selected() == 1, "actual movement table");
            int[] anchors = {0};
            refused(Status.REFUSED,
                    ()
                        -> profile.openGround(groundAttempt(), GROUND_SOURCE,
                                              groundLimits(WORK, BYTES), host,
                                              (body, state, work) -> {
                                                  anchors[0]++;
                                                  return new Validation(Status.REFUSED, 1);
                                              }));
            require(anchors[0] == 1 && host.samples == 0 && host.validations == 0,
                    "refusal before planning effects");
            var attempt = groundAttempt();
            var invalid = new State(new Vec3(Double.NaN, 0, 0), ZERO, OptionalLong.empty(), 0);
            var invalidGoal = new GroundRequest.Attempt(
                attempt.world(), attempt.request(), attempt.body(), attempt.mesh(),
                attempt.gravity(), attempt.initial(), invalid);
            refused(Status.INVALID,
                    ()
                        -> profile.openGround(invalidGoal, GROUND_SOURCE, groundLimits(WORK, BYTES),
                                              host, (body, state, work) -> {
                                                  ++anchors[0];
                                                  return new Validation(Status.READY, 0);
                                              }));
            require(anchors[0] == 1, "invalid goal prevents the initial anchor callback");
            refused(Status.CALLBACK_FAILURE,
                    ()
                        -> profile.openGround(
                            attempt, GROUND_SOURCE, groundLimits(WORK, BYTES), host,
                            (body, state, work) -> new Validation(Status.PLANNING, 0)));
            var original = new AssertionError("anchor cause");
            try {
                profile.openGround(groundAttempt(), GROUND_SOURCE, groundLimits(WORK, BYTES), host,
                                   (body, state, work) -> { throw original; });
                throw new AssertionError("Expected anchor failure");
            } catch (PlanningException failed) {
                require(failed.report().status() == Status.CALLBACK_FAILURE &&
                            failed.report().work() == 1 && failed.getCause() == original,
                        "original anchor cause and spent work");
            }
        }
        try (var profile = BoundProfile.adopt(JniCompositionContract.profile(
                 NativeProfile.Domains.GROUND, List.of("host.surface")))) {
            refused(Status.UNSUPPORTED, () -> profile.openVolume(volumeAttempt(WORK), host));
            require(host.classifications == 0, "domain permission before classifier");
        }
    }
    private static void sessionRefusals() {
        var host = new Host();
        try (var profile = groundProfile(false)) {
            require(profile.repairChoice().isEmpty(), "static configuration only");
            for (long work : new long[] {0, WORK}) {
                var ground = refused(Status.UNSUPPORTED, () -> {
                    try (var session = profile.openGroundSession(groundAttempt(), GROUND_SOURCE,
                                                                 groundLimits(work, BYTES),
                                                                 REVISIONS, host, host)) {
                        throw new AssertionError("Static profile opened Ground session " +
                                                 session.report());
                    }
                });
                var volume = refused(Status.UNSUPPORTED, () -> {
                    try (var session = profile.openVolumeSession(volumeAttempt(work), REVISIONS,
                                                                 host, host)) {
                        throw new AssertionError("Static profile opened Volume session " +
                                                 session.report());
                    }
                });
                require(ground.work() == 0 && volume.work() == 0,
                        "session selection precedes Ground and Volume preparation");
            }
            var mixed = refused(Status.UNSUPPORTED, () -> {
                try (var session = profile.openMixedSession(mixedAttempt(), REVISIONS, host,
                                                            host::classify, host)) {
                    throw new AssertionError("Static profile opened mixed session " +
                                             session.report());
                }
            });
            require(mixed.work() == 0, "session selection precedes mixed composition");
        }
        require(host.samples == 0 && host.classifications == 0 && host.validations == 0,
                "a missing repair configuration never reaches the host");
    }
    private static void ownership() throws Exception {
        var host = new Host();
        try (var ground = groundProfile(false); var volume = volumeProfile(false)) {
            try (var plan =
                     ground.openGround(groundAttempt(), GROUND_SOURCE, groundLimits(WORK, BYTES),
                                       host, (body, state, work) -> {
                                           refused(Status.REENTRANT, volume::routingDomains);
                                           refused(Status.REENTRANT, ground::routingDomains);
                                           return new Validation(Status.READY, 0);
                                       })) {
                require(finish(plan).status() == Status.READY && !volume.routingDomains().isEmpty(),
                        "callback scope does not outlive the checked anchors");
            }
        }
        try (var profile = volumeProfile(false)) {
            var error = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    profile.routingDomains();
                } catch (Throwable cause) {
                    error.set(cause);
                }
            });
            thread.start();
            thread.join();
            require(error.get() instanceof PlanningException failed &&
                        failed.report().status() == Status.WRONG_THREAD,
                    "original owner-thread protocol");
            try (var plan = profile.openVolume(volumeAttempt(WORK), host)) {
                host.nested = () -> refused(Status.REENTRANT, profile::routingDomains);
                require(finish(plan).status() == Status.READY, "cross-owner reentry refused");
                host.nested = null;
            }
            var nativeProfile = NativeProfile.nativeValue(profile);
            try (var context = BoundContext.volume(
                     new NavigationContext.Volume(
                         WORLD, volumeAttempt(WORK).domain(), volumeAttempt(WORK).variants(),
                         new NavigationContext.VolumeSource(BYTES, BYTES, 1000),
                         new NavigationContext.GeometryLimits(BYTES, BYTES, 1024)),
                     host::classify,
                     new NavigationContext.Limits(0, 0, 1, BYTES, WORK, BYTES, BYTES), null, null);
                 var request = context.agent(BODY, new AgentPlanRequest.Limits(BYTES))
                                   .usingProfile((NavigationProfile)profile)
                                   .in(new AgentPlanRequest.World(WORLD, ZERO, host))
                                   .from(air(0))
                                   .goal(air(2));
                 var plan = request.open(REQUEST, WORK)) {
                require(nativeProfile == profile.nativeProfile(), "same typed owner");
                profile.close();
                context.close();
                request.close();
                require(finish(plan).status() == Status.READY,
                        "real public usingProfile capture survives all source closures");
            }
        }
    }
    private static void resources() {
        var host = new Host();
        try (var profile = groundProfile(false)) {
            var visited = new ArrayList<Long>();
            for (long budget : new long[] {0, 1}) {
                try {
                    profile.openGround(groundAttempt(), GROUND_SOURCE, groundLimits(budget, BYTES),
                                       host, (body, state, work) -> {
                                           visited.add(work);
                                           return new Validation(Status.READY, 0);
                                       });
                    throw new AssertionError("Expected dispatch work refusal");
                } catch (PlanningException failed) {
                    require(failed.report().status() == Status.WORK_LIMIT &&
                                failed.report().work() == budget,
                            "dispatch is debited before each distinct anchor");
                }
            }
            require(visited.equals(List.of(0L)), "no anchor called before its dispatch credit");
            var attempt = groundAttempt();
            var initial = attempt.initial();
            var position = initial.position();
            var same = new State(new Vec3(position.x(), -0.0, position.z()), initial.velocity(),
                                 initial.support(), initial.hostState());
            var stationary =
                new GroundRequest.Attempt(attempt.world(), attempt.request(), attempt.body(),
                                          attempt.mesh(), attempt.gravity(), initial, same);
            try {
                profile.openGround(stationary, GROUND_SOURCE, groundLimits(5, 0), host,
                                   (body, state, work) -> {
                                       visited.add(work);
                                       return new Validation(Status.READY, 2);
                                   });
                throw new AssertionError("Expected geometry input refusal");
            } catch (PlanningException failed) {
                require(failed.report().status() == Status.MEMORY_LIMIT &&
                            failed.report().work() == 3 && visited.equals(List.of(0L, 4L)),
                        "one dispatch for numerically equal anchors, including signed zero");
            }
            long exact;
            try (var plan = profile.openGround(
                     groundAttempt(), GROUND_SOURCE, groundLimits(WORK, BYTES), host,
                     (body, state, work) -> new Validation(Status.READY, 2))) {
                var report = finish(plan);
                require(report.status() == Status.READY, "baseline profile grant");
                exact = report.work();
            }
            try (var plan = profile.openGround(
                     groundAttempt(), GROUND_SOURCE, groundLimits(exact, BYTES), host,
                     (body, state, work) -> new Validation(Status.READY, 2))) {
                var report = finish(plan);
                require(report.status() == Status.READY && report.work() == exact,
                        "exact cumulative geometry/anchor/planning grant");
            }
            try {
                try (var plan = profile.openGround(
                         groundAttempt(), GROUND_SOURCE, groundLimits(exact - 1, BYTES), host,
                         (body, state, work) -> new Validation(Status.READY, 2))) {
                    require(finish(plan).status() == Status.WORK_LIMIT,
                            "one credit less is refused");
                }
            } catch (PlanningException failed) {
                require(failed.report().status() == Status.WORK_LIMIT, "opening grant refusal");
            }
            try {
                profile.openGround(groundAttempt(), GROUND_SOURCE, groundLimits(WORK, 0), host,
                                   (body, state, work) -> new Validation(Status.READY, 2));
                throw new AssertionError("Expected input memory refusal");
            } catch (PlanningException failed) {
                require(failed.report().status() == Status.MEMORY_LIMIT &&
                            failed.report().work() == 6,
                        "failure preserves consumed anchor prefix");
            }
        }
    }
    private static MixedRequest.Attempt mixedAttempt() {
        var original = NavigationContextContract.GROUND.mesh();
        var triangles = new ArrayList<Triangle>();
        for (double x : new double[] {0, 8}) {
            var a = new Vec3(x, 0, 0);
            var b = new Vec3(x, 0, 4);
            var c = new Vec3(x + 4, 0, 4);
            var d = new Vec3(x + 4, 0, 0);
            triangles.add(new Triangle(a, b, c));
            triangles.add(new Triangle(a, c, d));
        }
        var mesh = new GroundRequest.Mesh(
            triangles, ZERO, original.up(), new Bounds(new Vec3(-1, -1, -1), new Vec3(13, 4, 5)),
            original.cellSize(), original.cellHeight(), original.bodyHeight(),
            original.bodyRadius(), original.climb(), original.inputError(), original.slopeDegrees(),
            original.contourErrorCells(), original.edgeLengthCells(), original.minimumRegionCells(),
            original.mergeRegionCells(), original.verticesPerPolygon());
        var ground = new GroundRequest.Attempt(WORLD, REQUEST, BODY, mesh, ZERO, ground(1, 1),
                                               ground(11, 1));
        var volume = new MixedRequest.VolumeGeometry(
            new VolumeRequest.Domain(ZERO, new Bounds(new Vec3(-1, -1, -1), new Vec3(13, 4, 5)), 3),
            List.of(new VolumeRequest.Variant(SPEED, 8)), BYTES, BYTES, 1024, BYTES, BYTES, 1000);
        String link = "host.link\u0000é";
        return new MixedRequest.Attempt(
            ground, GROUND_SOURCE, groundLimits(WORK, BYTES), volume,
            new MixedRequest.ProfilePort(
                ground(3, 1), new State(new Vec3(3, 1, 1), SPEED, OptionalLong.empty(), 8), link,
                2),
            new MixedRequest.ProfilePort(
                ground(9, 1), new State(new Vec3(9, 1, 1), SPEED, OptionalLong.empty(), 8), link,
                2),
            List.of("host.surface"), List.of("host.space"));
    }
    private static void consumers() {
        phases();
        oriented();
        var host = new Host();
        var keys = List.of("host.surface", "host.space", "host.link\u0000é");
        // Host configuration limits automatic Ground proposals to nearby states; the
        // explicit crossings then provide the only permitted route across the gap.
        try (var profile = BoundProfile.adopt(JniCompositionContract.profile(
                 NativeProfile.Domains.GROUND_AND_VOLUME, keys, Optional.empty(), 2));
             var plan = profile.openMixed(mixedAttempt(), host, host::classify)) {
            var report = finish(plan);
            require(report.status() == Status.READY && report.phases() >= 5,
                    "actual mixed round-trip " + report);
        }
        try (var profile = BoundProfile.adopt(JniCompositionContract.profile(
                 NativeProfile.Domains.GROUND_AND_VOLUME, keys, Optional.of(REPAIR), 2));
             var session =
                 profile.openMixedSession(mixedAttempt(), REVISIONS, host, host::classify, host)) {
            profile.close();
            require(finish(session).plan().status() == Status.READY, "actual mixed repair session");
            var ports = session.ports();
            long[] ids = new long[4];
            var copied = session.copySourcePorts(ids, 4 * Long.BYTES);
            require(copied.status() == Status.READY && ports.source().equals(copied.source()) &&
                        ports.departure().from() == ids[0] &&
                        ports.departure().target() == ids[1] && ports.arrival().from() == ids[2] &&
                        ports.arrival().target() == ids[3],
                    "actual source-qualified crossings");
        }
        var request = new NavigationRequest(new Revision(20, 1), Optional.empty(), Optional.empty(),
                                            OptionalLong.empty());
        var navLimits = new NavigationRequest.Limits(WORK, 4096, 16, 4096, 16, 16);
        var movement = new MovementRequest(Optional.empty(), List.of());
        var movementLimits = new MovementRequest.Limits(navLimits, BYTES, BYTES, BYTES);
        var sections = NavigationSections.builder().build();
        var sectionLimits = new NavigationSections.Limits(movementLimits, BYTES, 16, BYTES, WORK);
        try (var profile = volumeProfile(false); var a = profile.forRequest(request, navLimits);
             var b = profile.forRequest(request, movement, movementLimits);
             var c = profile.forRequest(request, sections, sectionLimits);
             var d = profile.forRequest(request, sections, movement, sectionLimits)) {
            profile.close();
            require(a.requestReport().isPresent() && b.movementRequestReport().isPresent() &&
                        c.sectionRequestReport().isPresent() &&
                        d.sectionRequestReport().isPresent(),
                    "four actual native request reports");
            try (var plan = d.openVolume(volumeAttempt(WORK), host)) {
                require(finish(plan).status() == Status.READY,
                        "request snapshot owns its real configuration");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI whole profile facade " + category + ": OK");
    }
    private static void phases() {
        for (int form = 0; form < 4; ++form) {
            try (var choice = JniStandaloneSteeringContract.recipe("rgn.seek");
                 var fixture =
                     new JniPublicProfileContract.Fixture(form < 2 ? choice : null, false, false);
                 var profile = BoundProfile.adopt(fixture.profile)) {
                var inspection = new NativeChoice.InspectionLimits(4096, 4096, 16, WORK);
                var captured = form < 2
                                   ? fixture.profile.choice(false, BYTES, inspection)
                                   : BoundChoices.capture(() -> choice.share(BYTES), inspection);
                try (var recipe = (SteeringRecipe)captured.choice().orElseThrow()) {
                    var boundary = new SteeringPhase.Boundary(
                        new Revision(800, 1),
                        (permit, input, phase, path,
                         work) -> new SteeringPhase.BoundaryProof(Status.READY, 1));
                    var prepared = switch (form) {
                        case 0 -> profile.prepareSteeringPhase(fixture.request(), fixture.host);
                        case 1 ->
                            profile.prepareSteeringPhase(fixture.request(), fixture.host, boundary);
                        case 2 ->
                            profile.prepareSteeringPhase(recipe, fixture.request(), fixture.host);
                        case 3 ->
                            profile.prepareSteeringPhase(recipe, fixture.request(), fixture.host,
                                                         boundary);
                        default -> throw new AssertionError();
                    };
                    require(prepared.diagnostics().status() == Status.READY &&
                                prepared.phase().isPresent(),
                            "actual whole-profile phase form " + form + " " +
                                prepared.diagnostics());
                    fixture.phase = prepared.phase().orElseThrow();
                    recipe.close();
                    profile.close();
                    fixture.step();
                    if ((form & 1) == 0)
                        fixture.finish();
                }
            }
        }
    }
    private static BoundProfile orientedProfile(boolean ground) {
        var description = new MovementDescription(
            20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
            ground ? EndpointSupport.REQUIRED : EndpointSupport.FORBIDDEN, OptionalDouble.empty(),
            true, Optional.empty());
        try (var catalogue =
                 NativeCatalogue
                     .create(new Revision(90, 1),
                             List.of(new MovementCatalogue.Entry(
                                 "host.motion",
                                 new MovementCatalogue.Declared(new Revision(30, 1), description),
                                 new MovementCatalogue.Generation(100, List.of(2.0)))),
                             new NativeCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var selected =
                 catalogue
                     .select(List.of("host.motion"), List.of(),
                             new NativeSelection.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .selection()
                     .orElseThrow()) {
            return BoundProfile.adopt(JniFollowingContract.profile(
                "rgn.seek", true, Optional.empty(), Optional.empty(), Optional.of(selected),
                Optional.of(new Revision(99, 1))));
        }
    }
    private static void orientationRefusals() {
        var host = new Host();
        var facing = new JniPublicSessionContract.Facing();
        OrientedFollowing.PoseSampler pose = (request, time, work) -> {
            throw new AssertionError("preflight called host pose");
        };
        var controls = NativeAgentRequest.controls();
        var stale = new OrientedFollowing.Binding(new Revision(99, 2), facing, pose, BYTES);
        var small = new OrientedFollowing.Binding(new Revision(99, 1), facing, pose,
                                                  controls.followingWorldBytes() - 1);
        var staticOnly = new OrientedFollowing.Binding(new Revision(99, 1), facing, pose,
                                                       controls.followingWorldBytes());
        var insufficientSession = new OrientedFollowing.SessionBinding(staticOnly, pose);
        try (var profile = orientedProfile(true)) {
            var attempt = groundAttempt();
            refused(Status.UNSUPPORTED,
                    ()
                        -> profile.openGround(attempt, GROUND_SOURCE, groundLimits(0, 0), host,
                                              (body, state, work) -> {
                                                  throw new AssertionError(
                                                      "preflight called anchors");
                                              }));
            refused(Status.STALE,
                    ()
                        -> profile.openGroundWithOrientation(
                            attempt, GROUND_SOURCE, groundLimits(0, 0), host, null, stale));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> profile.openGroundWithOrientation(
                            attempt, GROUND_SOURCE, groundLimits(WORK, BYTES), host, null, small));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> profile.openGroundSession(attempt, GROUND_SOURCE,
                                                     groundLimits(WORK, BYTES), REVISIONS, host,
                                                     host, insufficientSession));
            refused(Status.UNSUPPORTED,
                    () -> profile.openMixed(mixedAttempt(), host, host::classify));
        }
        try (var profile = orientedProfile(false)) {
            var attempt = volumeAttempt(0);
            refused(Status.UNSUPPORTED, () -> profile.openVolume(attempt, host));
            refused(Status.STALE, () -> profile.openVolumeWithOrientation(attempt, host, stale));
            refused(Status.MEMORY_LIMIT,
                    ()
                        -> profile.openVolumeSession(volumeAttempt(WORK), REVISIONS, host, host,
                                                     insufficientSession));
            refused(Status.UNSUPPORTED,
                    ()
                        -> profile.openMixedSession(mixedAttempt(), REVISIONS, host, host::classify,
                                                    host));
        }
        require(host.samples == 0 && host.classifications == 0 && host.validations == 0 &&
                    facing.observes == 0,
                "all declaration refusals precede host calls");
    }
    private static void oriented() {
        var host = new Host();
        host.sampleTrajectory = true;
        var facing = new JniPublicSessionContract.Facing();
        var controls = NativeAgentRequest.controls();
        long inputBytes = 1024;
        for (boolean ground : List.of(true, false)) {
            int[] live = {0};
            var binding = new OrientedFollowing.Binding(
                new Revision(99, 1), facing, (request, time, work) -> {
                    live[0]++;
                    return new OrientedFollowing.PoseSample(Status.READY,
                                                            request.initial().hostState(), 1);
                }, controls.followingWorldBytes());
            try (var profile = orientedProfile(ground)) {
                try (var plan = ground ? profile.openGroundWithOrientation(
                                             groundAttempt(), GROUND_SOURCE,
                                             groundLimits(WORK, inputBytes), host, null, binding)
                                       : profile.openVolumeWithOrientation(
                                             volumeAttempt(WORK, inputBytes), host, binding)) {
                    var report = finish(plan);
                    require(report.status() == Status.READY,
                            "actual static oriented world " + ground + " " + report);
                    var driver = new ExecutionDriver(BODY, WORLD,
                                                     ground ? groundAttempt().initial() : air(0));
                    var permission =
                        new PathFollowing.Permissions(plan.followingGuide().orElseThrow(),
                                                      new Revision(700, 1), List.of(0L), List.of());
                    var admitted = plan.follow(
                        new PathFollowing.Request(permission, new Revision(701, 1),
                                                  new Revision(500, 1), BYTES, BYTES, WORK));
                    require(admitted.committed(), "actual oriented plan admission " + admitted);
                    JniPublicPlanContract.journey(admitted.execution().orElseThrow(), driver);
                    // The sole final phase is immutable and keeps its certified pose.
                    // OrientedFollowing::evaluate intentionally skips observation/preference
                    // callbacks here; active callbacks are exercised by the multi-phase regression.
                    require(report.phases() == 1 && facing.observes == 0 && live[0] == 0,
                            "certified single-phase oriented replay avoids unnecessary queries " +
                                ground);
                }
                var sessionBinding =
                    new OrientedFollowing.Binding(binding.frame(), binding.host(), binding.pose(),
                                                  controls.followingSessionBytes());
                var following =
                    new OrientedFollowing.SessionBinding(sessionBinding, (request, time, work) -> {
                        return new OrientedFollowing.PoseSample(Status.READY,
                                                                request.initial().hostState(), 1);
                    });
                try (var session =
                         ground ? profile.openGroundSession(groundAttempt(), GROUND_SOURCE,
                                                            groundLimits(WORK, inputBytes),
                                                            REVISIONS, host, host, following)
                                : profile.openVolumeSession(volumeAttempt(WORK, inputBytes),
                                                            REVISIONS, host, host, following)) {
                    profile.close();
                    var report = finish(session);
                    require(report.plan().status() == Status.READY,
                            "retained oriented session " + ground);
                    var change = new NavigationSession.Change(
                        report.source(), report.graph(), new Revision(900, 2), new Revision(17, 2),
                        new Revision(7, 3), WORK, BYTES);
                    require(session.repair(change, new long[0], host).status() ==
                                Status.UNSUPPORTED,
                            "snapshot pose cannot be dropped by repair " + ground);
                    var permission =
                        new PathFollowing.Permissions(session.followingGuide().orElseThrow(),
                                                      new Revision(702, 1), List.of(0L), List.of());
                    require(session
                                .follow(new PathFollowing.Request(permission, new Revision(703, 1),
                                                                  new Revision(501, 1), BYTES,
                                                                  BYTES, WORK))
                                .committed(),
                            "actual oriented session admission");
                    var driver = new ExecutionDriver(BODY, WORLD,
                                                     ground ? groundAttempt().initial() : air(0));
                    JniPublicPlanContract.journey(session.execution(), driver);
                }
            }
        }
    }
}
