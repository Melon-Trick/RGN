// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.ArrayList;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.Set;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.SessionRevisions;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationContext.CreationException;
import rgn.navigation.context.NavigationContext.GeometryLimits;
import rgn.navigation.context.NavigationContext.Ground;
import rgn.navigation.context.NavigationContext.Volume;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.following.PathFollowing;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.execution.NavigationRecovery.Continuation;
import rgn.navigation.execution.NavigationRecovery.Action;
import rgn.movement.Observation;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.NamedMove;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ExecutionDriver.references;

/** Real kernel contexts, native snapshots and the existing command integration host. */
public final class NavigationContextContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final long WORK = 10000000;
    private static final AgentPlanRequest.Limits REQUEST_LIMITS = new AgentPlanRequest.Limits(4096);
    static final NavigationContext.Limits LIMITS =
        new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 8192);
    private static final GeometryLimits GEOMETRY = new GeometryLimits(1 << 22, 1 << 20, 1024);
    private static final SessionRevisions REVISIONS =
        new SessionRevisions(new Revision(23, 1), new Revision(24, 1), REQUEST);
    static final Volume VOLUME =
        new Volume(WORLD, new VolumeRequest.Domain(ZERO, new Bounds(ZERO, new Vec3(8, 8, 8)), 2),
                   List.of(new VolumeRequest.Variant(ZERO, 0)),
                   new VolumeSource(1 << 20, 1 << 20, 128), GEOMETRY);
    static final Ground GROUND = new Ground(
        WORLD,
        new GroundRequest.Mesh(List.of(new Triangle(ZERO, new Vec3(0, 0, 8), new Vec3(8, 0, 8)),
                                       new Triangle(ZERO, new Vec3(8, 0, 8), new Vec3(8, 0, 0))),
                               ZERO, GroundRequest.Up.POSITIVE_Y,
                               new Bounds(new Vec3(-1, -1, -1), new Vec3(9, 4, 9)), .5, .25, 1, .2,
                               .5, 1e-5, 45, 1.3F, 12, 0, 0, 6),
        new GroundSource(1, 1, 128, 1 << 20), GEOMETRY);
    private static void require(boolean valid, String text) {
        if (!valid)
            throw new AssertionError(text);
    }
    static State initial(boolean flying) {
        return new State(new Vec3(1, flying ? 2 : .5, 1), ZERO,
                         flying ? OptionalLong.empty() : OptionalLong.of(1), 0);
    }
    static State terminal(boolean flying) {
        var state = initial(flying);
        return new State(new Vec3(7, state.position().y(), 1), ZERO, state.support(), 0);
    }
    static final class Host
        implements MovementValidator, GroundHost.Sampler, VolumeHost.Classifier {
        long samples, classifications, validations;
        Status validation = Status.READY;
        boolean upperVolumeBlocked;
        RuntimeException sampleError, validateError, classifyError;
        Runnable reenter;
        @Override
        public GroundHost.Sample sample(int polygon, Vec3 point, long available) {
            ++samples;
            if (sampleError != null)
                throw sampleError;
            return new GroundHost.Sample(
                Status.READY,
                new State(new Vec3(point.x(), .5, point.z()), ZERO, OptionalLong.of(1), 0), 1);
        }
        @Override
        public VolumeHost.Classification classify(Bounds bounds, long available) {
            ++classifications;
            if (classifyError != null)
                throw classifyError;
            var region = !upperVolumeBlocked || bounds.maximum().y() <= 4 ? VolumeHost.Region.FREE
                         : bounds.minimum().y() >= 4 ? VolumeHost.Region.BLOCKED
                                                     : VolumeHost.Region.MIXED;
            return new VolumeHost.Classification(Status.READY, region, 1);
        }
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long available) {
            ++validations;
            require(body == 42 && phase.model().identity() == 3, "same host body/model");
            if (reenter != null) {
                var action = reenter;
                reenter = null;
                action.run();
            }
            if (validateError != null)
                throw validateError;
            return new Validation(validation, 1);
        }
    }
    static NavigationContext context(boolean flying, Host host, NavigationContext.Limits limits) {
        return flying ? NavigationContext.volume(VOLUME, host, limits)
                      : NavigationContext.ground(GROUND, host, limits);
    }
    static NavigationContext selectedContext(boolean flying, Host host,
                                             NavigationContext.Limits limits,
                                             SearchRegistry search) {
        return flying ? NavigationContext.volume(VOLUME, host, limits, search)
                      : NavigationContext.ground(GROUND, host, limits, search);
    }
    static NavigationProfile.Builder profileBuilder(boolean flying,
                                                    ProfileComposition.Settings settings) {
        return profileBuilder(flying, settings, 100);
    }

    static NavigationProfile.Builder profileBuilder(boolean flying,
                                                    ProfileComposition.Settings settings,
                                                    double generationDistance) {
        var motion = new CubicMovement(
            new Revision(3, 1), 100, 100, 100, 10, generationDistance, 2, 1, 0, 0,
            MovementMetric.SPATIAL, flying ? Contact.ENDPOINT_SUPPORT : Contact.CONTINUOUS_SUPPORT,
            flying ? EndpointSupport.FORBIDDEN : EndpointSupport.REQUIRED);
        var builder =
            settings == null ? NavigationProfile.profile() : NavigationProfile.profile(settings);
        return builder
            .movements(List.of(new NamedMove("host.custom", motion, OptionalDouble.of(100))),
                       List.of("host.custom"))
            .routing(SearchStrategy.A_STAR)
            .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .125))
            .limits(new NavigationProfile.Limits(1024, 2048, 1 << 22, 1 << 20, 1 << 20, 128,
                                                 1 << 20, 1 << 20, 65536));
    }
    static NavigationProfile profile(boolean flying) {
        try (var builder = profileBuilder(flying, null)) {
            return builder
                .repair(new RepairSettings(new Revision(202, 1), IncrementalStrategy.LPA_STAR,
                                           1 << 20, 128))
                .resolve(new Revision(200, 1), new Revision(201, 1),
                         new NavigationProfile.SetupLimits(WORK, 8192, 1, 64, 8192, 8192));
        }
    }
    static World world(boolean flying, Host host) {
        return new World(WORLD, new Vec3(0, flying ? 0 : -10, 0), host);
    }
    private static AgentPlanRequest request(NavigationContext context, Host host, boolean flying,
                                            boolean repair) {
        var request = context.agent(42, REQUEST_LIMITS);
        boolean success = false;
        try (var profile = profile(flying)) {
            request.usingProfile(profile)
                .in(world(flying, host))
                .from(initial(flying))
                .goal(terminal(flying));
            if (repair)
                request.planning(world(flying, host));
            success = true;
            return request;
        } finally {
            if (!success)
                request.close();
        }
    }
    static NavigationPlan.Report ready(NavigationPlan plan) {
        var report = plan.report();
        for (int tick = 0; tick < 10000 && report.status() == Status.PLANNING; ++tick)
            report = plan.advance(64);
        require(report.status() == Status.READY && report.phases() > 0,
                "real static path prepared: " + report);
        return report;
    }
    static NavigationSession.Report ready(NavigationSession session) {
        var report = session.report();
        for (int tick = 0; tick < 10000 && report.plan().status() == Status.PLANNING; ++tick)
            report = session.advance(64);
        require(report.plan().status() == Status.READY && report.episode() == 1,
                "real repair path prepared: " + report);
        return report;
    }
    private static PlanningException refused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Missing refusal: " + status);
        } catch (PlanningException error) {
            require(error.report().status() == status, "refusal status: " + error.report());
            return error;
        }
    }
    private static void values() {
        for (boolean flying : new boolean[] {false, true}) {
            var host = new Host();
            try (var context = context(flying, host, LIMITS);
                 var request = request(context, host, flying, false)) {
                require(context.report().captureWork() > 0 && context.report().residentBytes() > 0,
                        "native setup statistics");
                long classified = host.classifications;
                try (var first = request.open(REQUEST, WORK);
                     var second = request.open(new Revision(25, 1), WORK)) {
                    ready(first);
                    ready(second);
                    require(first.phase(0).orElseThrow().initial().equals(initial(flying)),
                            "native copied endpoints/profile");
                    require(host.classifications == classified,
                            "setup not reconstructed by two native opens");
                }
            }
        }
    }
    private static void ownership() throws Exception {
        var host = new Host();
        try (var context = context(false, host, LIMITS);
             var request = request(context, host, false, false)) {
            context.close();
            var wrong = new AtomicReference<Throwable>();
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    request.close();
                } catch (Throwable error) {
                    wrong.set(error);
                }
            });
            thread.join();
            require(wrong.get() instanceof PlanningException error &&
                        error.report().status() == Status.WRONG_THREAD &&
                        error.getCause() instanceof WrongThreadException,
                    "wrong-thread close before native call");
            try (var plan = request.open(REQUEST, WORK)) {
                var replacement = new Host();
                request.in(world(false, replacement));
                host.reenter = () -> {
                    refused(Status.REENTRANT, request::close);
                    refused(Status.REENTRANT, context::close);
                    try {
                        NavigationContext.volume(VOLUME, new Host(), LIMITS);
                        throw new AssertionError("nested context");
                    } catch (CreationException error) {
                        require(error.report().status() == Status.REENTRANT,
                                "nested context refused without fabricated outputs");
                    }
                };
                ready(plan);
                require(host.reenter == null && replacement.validations == 0,
                        "real callback reentrancy and request capture exercised");
            }
            for (int i = 0; i < 256; ++i)
                request.in(world(false, host)).planning(world(false, host));
            var currentLast = new Host();
            var planningLast = new Host();
            long originalValidations = host.validations;
            request.in(world(false, currentLast)).planning(world(false, planningLast));
            try (var session = request.openSession(REVISIONS, WORK)) {
                ready(session);
                require(session.admit(new Revision(45, 1), WORK).committed(),
                        "replaced callback scopes admit through the same authority");
                drive(session.execution(), new ExecutionDriver(42, WORLD, initial(false)));
                require(currentLast.validations > 0 && planningLast.validations > 0 &&
                            host.validations == originalValidations,
                        "only the final current/planning callbacks execute after replacements");
            }
        }
        host = new Host();
        try (var context = context(false, host, LIMITS);
             var request = request(context, host, false, false);
             var plan = request.open(REQUEST, WORK)) {
            request.close();
            context.close();
            ready(plan);
            drive(plan.admit(new Revision(46, 1)), new ExecutionDriver(42, WORLD, initial(false)));
        }
    }
    static void drive(MovementExecution execution, ExecutionDriver host) {
        for (int tick = 0;
             tick < 10000 && execution.report().phase() != MovementExecution.Phase.COMPLETED;
             ++tick) {
            var proposal = execution.propose(host.current, .125);
            var command = proposal.command().orElseThrow();
            var receipt = host.apply(command, references(execution, command));
            execution.acknowledge(receipt);
        }
        var report = execution.report();
        require(report.phase() == MovementExecution.Phase.COMPLETED &&
                    report.arrival().isPresent() && host.current.owner().isEmpty() &&
                    Math.abs(host.current.state().position().x() - 7) < 1e-6 && host.effects > 0,
                "physical arrival from native acceleration commands");
    }
    private static void journeys() {
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true}) {
                var host = new Host();
                try (var context = context(flying, host, LIMITS);
                     var request = request(context, host, flying, repair)) {
                    var domain = flying ? Domain.VOLUME : Domain.GROUND;
                    request.from(domain, initial(flying)).goal(domain, terminal(flying));
                    var physical = new ExecutionDriver(42, WORLD, initial(flying));
                    if (repair) {
                        try (var session = request.openSession(REVISIONS, WORK)) {
                            var report = ready(session);
                            require(report.source().identity() == 23 &&
                                        report.graph().identity() == 24,
                                    "native revisions preserved");
                            var admitted = session.admit(new Revision(45, 1), WORK);
                            require(admitted.committed(), "explicit session admission");
                            drive(session.execution(), physical);
                        }
                    } else {
                        try (var plan = request.open(REQUEST, WORK)) {
                            ready(plan);
                            drive(plan.admit(new Revision(45, 1)), physical);
                        }
                    }
                }
            }
    }
    private static NavigationContext.Limits caps(long work, long wireBytes, long inputBytes) {
        return new NavigationContext.Limits(0, 0, 1, 65536, work, inputBytes, wireBytes);
    }
    private static void creationRefused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Missing context refusal");
        } catch (CreationException error) {
            require(error.report().status() == status, "context refusal " + error.report());
        }
    }
    private static void resources() {
        for (boolean flying : new boolean[] {false, true}) {
            var host = new Host();
            long setupWork, wire;
            try (var context = context(flying, host, LIMITS)) {
                setupWork = context.report().work();
                wire = context.report().wireBytes();
            }
            try (var context = context(flying, host, caps(setupWork, wire, 1024))) {
                for (boolean repair : new boolean[] {false, true}) {
                    try (var request = request(context, host, flying, repair)) {
                        long exact;
                        if (repair) {
                            try (var session = request.openSession(REVISIONS, WORK)) {
                                exact = ready(session).plan().work();
                            }
                        } else {
                            try (var plan = request.open(REQUEST, WORK)) {
                                exact = ready(plan).work();
                            }
                        }
                        if (repair) {
                            try (var session = request.openSession(REVISIONS, exact)) {
                                ready(session);
                            }
                        } else {
                            try (var plan = request.open(REQUEST, exact)) {
                                ready(plan);
                            }
                        }
                        long missing = exact - 1;
                        if (repair) {
                            try (var session = request.openSession(REVISIONS, missing)) {
                                var report = session.report();
                                for (int i = 0;
                                     i < 10000 && report.plan().status() == Status.PLANNING; ++i)
                                    report = session.advance(64);
                                require(report.plan().status() == Status.WORK_LIMIT,
                                        "insufficient session grant");
                            }
                        } else {
                            try (var plan = request.open(REQUEST, missing)) {
                                var report = plan.report();
                                for (int i = 0; i < 10000 && report.status() == Status.PLANNING;
                                     ++i)
                                    report = plan.advance(64);
                                require(report.status() == Status.WORK_LIMIT,
                                        "insufficient static grant");
                            }
                        }
                        if (repair)
                            refused(Status.WORK_LIMIT, () -> {
                                try (var ignored = request.openSession(REVISIONS, 0)) {
                                }
                            });
                        else
                            refused(Status.WORK_LIMIT, () -> {
                                try (var ignored = request.open(REQUEST, 0)) {
                                }
                            });
                        System.out.println("context " + (flying ? "volume" : "ground") +
                                           " repair=" + repair + " work=" + exact);
                    }
                }
                var controls = NativeAgentRequest.controls();
                try (var empty = context.agent(42, new AgentPlanRequest.Limits(0))) {
                    refused(Status.MEMORY_LIMIT, () -> empty.in(world(flying, host)));
                }
                try (var tiny = context.agent(
                         42, new AgentPlanRequest.Limits(controls.worldBytes() - 1))) {
                    refused(Status.MEMORY_LIMIT, () -> tiny.in(world(flying, host)));
                }
                try (var exact = context.agent(42, new AgentPlanRequest.Limits(controls.worldBytes()))) {
                    exact.in(world(flying, host));
                }
                try (var exact =
                         context.agent(42, new AgentPlanRequest.Limits(controls.stateBytes()))) {
                    var domain = flying ? Domain.VOLUME : Domain.GROUND;
                    exact.from(domain, initial(flying)).goal(domain, terminal(flying));
                }
                try (var shortWire =
                         context.agent(42, new AgentPlanRequest.Limits(controls.stateBytes() - 1))) {
                    var domain = flying ? Domain.VOLUME : Domain.GROUND;
                    refused(Status.MEMORY_LIMIT, () -> shortWire.from(domain, initial(flying)));
                    refused(Status.MEMORY_LIMIT, () -> shortWire.goal(domain, terminal(flying)));
                }
            }
            creationRefused(Status.WORK_LIMIT,
                            () -> context(flying, host, caps(setupWork - 1, wire, 1024)));
            long classifications = host.classifications;
            creationRefused(Status.MEMORY_LIMIT,
                            () -> context(flying, host, caps(WORK, wire - 1, 1024)));
            creationRefused(Status.MEMORY_LIMIT, () -> context(flying, host, caps(WORK, wire, 0)));
            require(host.classifications == classifications,
                    "refused setup does not call classifier");
            System.out.println("context setup " + (flying ? "volume" : "ground") +
                               " work=" + setupWork + " wire=" + wire);
        }
    }
    private static void epochs() {
        for (boolean flying : new boolean[] {false, true}) {
            var host = new Host();
            try (var context = context(flying, host, LIMITS);
                 var request = request(context, host, flying, false)) {
                var marker = new IllegalStateException("owned host validation failure");
                host.validateError = marker;
                try {
                    try (var plan = request.open(REQUEST, WORK)) {
                        ready(plan);
                    }
                    throw new AssertionError("callback failure missing");
                } catch (PlanningException error) {
                    require(error.report().status() == Status.CALLBACK_FAILURE &&
                                error.getCause() == marker,
                            "request callback exception retained");
                }
                host.validateError = null;
                try (var plan = request.open(REQUEST, WORK)) {
                    ready(plan);
                }
                host.validation = Status.COLLISION;
                try (var plan = request.open(REQUEST, WORK)) {
                    var report = plan.report();
                    for (int i = 0; i < 10000 && report.status() == Status.PLANNING; ++i)
                        report = plan.advance(64);
                    require(report.status() == Status.NO_PATH,
                            "physical refusal is not a successful path");
                }
                host.validation = Status.READY;
            }
            host = new Host();
            try (var context = context(flying, host, LIMITS);
                 var request = request(context, host, flying, true)) {
                refused(Status.UNSUPPORTED, () -> {
                    try (var ignored = request.open(REQUEST, WORK)) {
                    }
                });
                var frozen = new Host();
                var marker = new IllegalStateException("owned planning snapshot failure");
                frozen.validateError = marker;
                request.planning(world(flying, frozen));
                try {
                    try (var session = request.openSession(REVISIONS, WORK)) {
                        ready(session);
                    }
                    throw new AssertionError("planning callback failure missing");
                } catch (PlanningException error) {
                    require(error.report().status() == Status.CALLBACK_FAILURE &&
                                error.getCause() == marker,
                            "planning callback exception retained");
                }
                frozen.validateError = null;
                try (var session = request.openSession(REVISIONS, WORK)) {
                    ready(session);
                }
                request.in(new World(new Revision(7, 2), ZERO, host));
                try (var session = request.openSession(REVISIONS, WORK)) {
                    var report = session.report();
                    for (int i = 0; i < 10000 && report.plan().status() == Status.PLANNING; ++i)
                        report = session.advance(64);
                    require(report.plan().status() == Status.STALE,
                            "current world does not replace planning snapshot");
                }
            }
        }
        var host = new Host();
        var marker = new IllegalStateException("owned context sampler failure");
        try (var context = context(false, host, LIMITS);
             var request = request(context, host, false, false)) {
            host.sampleError = marker;
            var error = refused(Status.CALLBACK_FAILURE, () -> {
                try (var ignored = request.open(REQUEST, WORK)) {
                }
            });
            require(error.getCause() == marker, "parent sampler error reaches plan opening");
            host.sampleError = null;
            try (var plan = request.open(REQUEST, WORK)) {
                ready(plan);
            }
        }
        host.classifyError = marker;
        try {
            context(true, host, LIMITS);
            throw new AssertionError("classifier failure");
        } catch (CreationException error) {
            require(error.report().status() == Status.CALLBACK_FAILURE &&
                        error.getCause() == marker,
                    "synchronous classifier exception retained");
        }
    }
    static ProfileComposition.Settings chainSettings(long work, long wire, long weights,
                                                     long stagingBytes) {
        return chainSettings(work, wire, weights, stagingBytes, 1);
    }
    static ProfileComposition.Settings chainSettings(long work, long wire, long weights,
                                                     long stagingBytes, long entries) {
        return new ProfileComposition.Settings(
            new ProfileComposition.Revisions(new Revision(190, 1), new Revision(200, 1),
                                             new Revision(200, 2)),
            new NavigationProfile.SetupLimits(work, 262144, entries, 64, 8192, 8192),
            new ProfileComposition.CaptureLimits(8192, 16, 32, 32, 64, 65536),
            new ProfileComposition.StagingLimits(4096, 8, stagingBytes, weights), 128, wire, 32,
            65536);
    }
    private static ProfileComposition.Settings chainSettings() {
        return chainSettings(WORK, 65536, 3, 65536);
    }
    private static NavigationRecovery recovery(boolean duringPhase) {
        return new NavigationRecovery(Optional.of(new NavigationRecovery.DeviationLimits(.2, .3)),
                                      Continuation.REPLAN, Continuation.WAIT_FOR_OBSERVATION,
                                      duringPhase);
    }
    private static NavigationProfile.Builder chainBuilder(boolean flying,
                                                          ProfileComposition.Settings settings,
                                                          List<Double> weights, boolean duringPhase,
                                                          boolean permit) {
        return chainBuilder(flying, settings, weights, duringPhase, permit, null);
    }
    private static NavigationProfile.Builder chainBuilder(boolean flying,
                                                          ProfileComposition.Settings settings,
                                                          List<Double> weights, boolean duringPhase,
                                                          boolean permit, SteeringProgram program) {
        var builder = program == null ? profileBuilder(flying, settings)
                                      : profileBuilder(flying, settings, 4);
        boolean success = false;
        try {
            var steering = builder.routing()
                               .repair(new RepairSettings(new Revision(202, 1),
                                                          flying && program != null
                                                              ? IncrementalStrategy.D_STAR_LITE
                                                              : IncrementalStrategy.LPA_STAR,
                                                          1 << 20, 128))
                               .end()
                               .steering(ProfileCompositionContract.steeringSettings());
            if (program != null)
                steering.program(program);
            var following = steering.end().following(new ProfileFollowing.Parameters(
                1, 64, new ProfileFollowing.Limits(2, 4, 8, 3, 128, 65536, 65536),
                Optional.empty()));
            if (program == null)
                following.linear("rgn.seek");
            else
                following.useSteeringProgram();
            following.weights(weights)
                .guideRecovery(4)
                .end()
                .execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536))
                .recovery(recovery(duringPhase))
                .end();
            if (permit)
                builder.requestPolicy(NavigationSections.Policy.allow(Section.EXECUTION));
            success = true;
            return builder;
        } finally {
            if (!success)
                builder.close();
        }
    }
    private static NavigationProfile.Builder chainBuilder(boolean flying,
                                                          ProfileComposition.Settings settings) {
        return chainBuilder(flying, settings, List.of(1., .5, 0.), false, true);
    }
    private static NavigationRequest inspectionRequest() {
        return new NavigationRequest(new Revision(210, 1), Optional.of(new Revision(211, 1)),
                                     Optional.empty(), OptionalLong.empty());
    }
    private static void chainAxes() {
        var frame = new Revision(191, 1);
        var normal = new Vec3(0, 1, 0);
        var axes = new NavigationSections.Axes(
            Optional.of("rgn.arrive"), Optional.of("rgn.strafe"), "rgn.look-ahead",
            OrientedFollowing.FacingTarget.TRANSLATION, Optional.of(normal), Optional.of(normal),
            Optional.of(new Vec3(1, 0, 0)));
        var common = new OrientedFollowing.Policy(
            new PathFollowing.Settings(
                null, 0, 64, List.of(),
                new PathFollowing.VelocityLimits(3, 8, .1, 1, OptionalDouble.empty(), 4, 65536),
                new PathFollowing.Limits(0, 4, 8, 3, 128, 65536, 0, 65536, 65536, 65536)),
            new OrientedFollowing.Axes("rgn.arrive", "rgn.strafe", "rgn.look-ahead",
                                       OrientedFollowing.FacingTarget.TRANSLATION, normal, normal,
                                       new Vec3(1, 0, 0), null, null, OptionalDouble.of(1),
                                       new Steering.FacingSettings(2, 4, 8)),
            frame, null);
        try (var builder = ProfileCompositionContract.builder(chainSettings())) {
            builder.requestPolicy(NavigationSections.Policy.allow(Section.FOLLOWING))
                .orientedFollowing(common)
                .routing()
                .repair(new RepairSettings(new Revision(202, 1), IncrementalStrategy.LPA_STAR,
                                           1 << 20, 128))
                .end()
                .following(new ProfileFollowing.Parameters(
                    0, 64, new ProfileFollowing.Limits(0, 4, 8, 3, 128, 65536, 65536),
                    Optional.empty()))
                .axes(axes)
                .guideRecovery(0)
                .end();
            try (var root = builder.resolve(new Revision(201, 1));
                 var inspected =
                     root.forRequest(inspectionRequest(), NavigationSections.builder().build(),
                                     SectionRequestContract.LIMITS)) {
                var report = inspected.sectionRequestReport().orElseThrow();
                for (var config :
                     List.of(report.configuration().orElseThrow(), report.repair().orElseThrow())) {
                    var following = config.following().orElseThrow();
                    var captured = following.axes().orElseThrow();
                    require(captured.equals(new NavigationSections.Axes(
                                axes.radial(), axes.tangential(), axes.facing(),
                                axes.facingTarget(), axes.tangentNormal(), axes.facingNormal(),
                                axes.reversalAxis(), Optional.of(frame))) &&
                                following.strategy().isEmpty() && following.weights().isEmpty() &&
                                following.maximumRecoveryPhases() == 0,
                            "native owned axis keys and normals survive both snapshots");
                }
                var following = report.configuration().orElseThrow().following().orElseThrow();
                try (var selected =
                         root.forRequest(inspectionRequest(),
                                         NavigationSections.builder().following(following).build(),
                                         SectionRequestContract.LIMITS)) {
                    var resolved =
                        selected.sectionRequestReport().orElseThrow().configuration().orElseThrow();
                    require(resolved.origins().request().equals(Set.of(Section.FOLLOWING)) &&
                                resolved.following().orElseThrow().equals(following),
                            "request captures oriented following under its own permission");
                }
                var host = new Host();
                try (var context = context(false, host, LIMITS);
                     var request = context.agent(42, REQUEST_LIMITS)) {
                    request.usingProfile(root)
                        .in(world(false, host))
                        .from(initial(false))
                        .goal(terminal(false));
                    long samples = host.samples, validations = host.validations;
                    refused(Status.UNSUPPORTED, () -> request.open(REQUEST, WORK));
                    var plain = world(false, host);
                    var oriented = new OrientedFollowingContract.Host(host);
                    var wrongFrame = new OrientedFollowing.Binding(
                        new Revision(frame.identity(), frame.revision() + 1), oriented,
                        oriented::sample, WORK);
                    request.in(new World(plain.revision(), plain.gravity(), plain.validator(),
                                         Optional.of(wrongFrame), Optional.empty()));
                    refused(Status.STALE, () -> request.open(REQUEST, WORK));
                    var binding =
                        new OrientedFollowing.Binding(frame, oriented, oriented::sample, WORK);
                    var current = new World(plain.revision(), plain.gravity(), plain.validator(),
                                            Optional.of(binding), Optional.empty());
                    request.in(current).planning(plain);
                    refused(Status.UNSUPPORTED, () -> request.openSession(REVISIONS, WORK));
                    var snapshot = new World(plain.revision(), plain.gravity(), plain.validator(),
                                             Optional.empty(), Optional.of(oriented::sample));
                    request.planning(snapshot).in(
                        new World(plain.revision(), plain.gravity(), plain.validator(),
                                  Optional.of(wrongFrame), Optional.empty()));
                    refused(Status.STALE, () -> request.openSession(REVISIONS, WORK));
                    require(host.samples == samples && host.validations == validations,
                            "incompatible services or revisions refuse before source callbacks");
                    request.in(current);
                    try (var session = request.openSession(REVISIONS, WORK)) {
                        ready(session);
                    }
                    try (var planRequest = context.agent(42, REQUEST_LIMITS)) {
                        planRequest.usingProfile(root)
                            .in(current)
                            .from(initial(false))
                            .goal(terminal(false));
                        try (var plan = planRequest.open(REQUEST, WORK)) {
                            ready(plan);
                        }
                    }
                    try (var replacement = profile(false)) {
                        request.usingProfile(replacement);
                        try (var session = request.openSession(REVISIONS, WORK)) {
                            ready(session);
                        }
                    }
                }
            }
        }
        try (var builder = ProfileCompositionContract.builder(chainSettings())) {
            builder.orientedFollowing(common)
                .following(new ProfileFollowing.Parameters(
                    0, 64, new ProfileFollowing.Limits(0, 4, 8, 3, 128, 65536, 65536),
                    Optional.empty()))
                .axes(axes)
                .guideRecovery(4)
                .end();
            refused(Status.INVALID, () -> builder.resolve(new Revision(201, 1)));
        }
    }
    private static void chainValues() {
        chainAxes();
        try (var builder = chainBuilder(false, chainSettings());
             var root = builder.resolve(new Revision(201, 1));
             var inspected =
                 root.forRequest(inspectionRequest(), NavigationSections.builder().build(),
                                 SectionRequestContract.LIMITS)) {
            var report = inspected.sectionRequestReport().orElseThrow();
            for (var config :
                 List.of(report.configuration().orElseThrow(), report.repair().orElseThrow())) {
                require(config.execution().recovery().orElseThrow().equals(recovery(false)),
                        "native recovery values in both snapshots");
                var following = config.following().orElseThrow();
                require(following.strategy().orElseThrow().equals("rgn.seek") &&
                            following.weights().equals(List.of(1., .5, 0.)) &&
                            following.maximumRecoveryPhases() == 4 &&
                            config.origins().profile().containsAll(
                                List.of(Section.FOLLOWING, Section.EXECUTION)),
                        "native following values/origins");
            }
            require(root.compositionReport().orElseThrow().staging().followingWeights() == 3,
                    "native weight capture counted");
            var replacement = NavigationSections.builder()
                                  .execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536))
                                  .build();
            try (var child = root.forRequest(inspectionRequest(), replacement,
                                             SectionRequestContract.LIMITS)) {
                var config =
                    child.sectionRequestReport().orElseThrow().configuration().orElseThrow();
                require(config.execution().recovery().isEmpty() &&
                            config.origins().request().contains(Section.EXECUTION),
                        "whole authorized section clears absent recovery");
            }
        }
        try (var builder = chainBuilder(false, chainSettings(), List.of(1., .5, 0.), false, false);
             var root = builder.resolve(new Revision(201, 1))) {
            refused(
                Status.REFUSED,
                ()
                    -> root.forRequest(inspectionRequest(),
                                       NavigationSections.builder()
                                           .execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536,
                                                                    Optional.of(recovery(false))))
                                           .build(),
                                       SectionRequestContract.LIMITS));
        }
    }
    private static AgentPlanRequest chainedRequest(NavigationContext context, Host host,
                                                   boolean flying, NavigationProfile profile) {
        return context.agent(42, REQUEST_LIMITS)
            .usingProfile(profile)
            .in(world(flying, host))
            .from(initial(flying))
            .goal(terminal(flying));
    }
    private static PathFollowing.Request followRequest(PathFollowing.Guide guide) {
        return new PathFollowing.Request(
            new PathFollowing.Permissions(guide, new Revision(44, 1), List.of(0L), List.of()),
            new Revision(46, 1), new Revision(45, 1), 65536, 65536, WORK);
    }
    private static void chainOwnership() {
        var weights = new ArrayList<>(List.of(1., .5, 0.));
        var host = new Host();
        try (var context = context(false, host, LIMITS);
             var builder = chainBuilder(false, chainSettings(), weights, false, true);
             var root = builder.resolve(new Revision(201, 1));
             var request = chainedRequest(context, host, false, root)) {
            weights.set(0, 99.);
            root.close();
            try (var plan = request.open(REQUEST, WORK)) {
                ready(plan);
                var admitted = plan.follow(followRequest(plan.followingGuide().orElseThrow()));
                require(admitted.status() == Status.READY && admitted.committed(),
                        "owned following data after setup/profile close");
                request.close();
                drive(admitted.execution().orElseThrow(),
                      new ExecutionDriver(42, WORLD, initial(false)));
            }
        }
    }
    private static void chainJourneys() {
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true}) {
                var host = new Host();
                try (var context = context(flying, host, LIMITS);
                     var builder = chainBuilder(flying, chainSettings());
                     var root = builder.resolve(new Revision(201, 1));
                     var request = chainedRequest(context, host, flying, root)) {
                    var physical = new ExecutionDriver(42, WORLD, initial(flying));
                    if (repair) {
                        request.planning(world(flying, host));
                        try (var session = request.openSession(REVISIONS, WORK)) {
                            ready(session);
                            var admitted = session.follow(
                                followRequest(session.followingGuide().orElseThrow()));
                            require(admitted.status() == Status.READY && admitted.committed(),
                                    "session uses fluent following");
                            drive(session.execution(), physical);
                        }
                    } else {
                        try (var plan = request.open(REQUEST, WORK)) {
                            ready(plan);
                            var admitted =
                                plan.follow(followRequest(plan.followingGuide().orElseThrow()));
                            require(admitted.status() == Status.READY && admitted.committed(),
                                    "static uses fluent following");
                            drive(admitted.execution().orElseThrow(), physical);
                        }
                    }
                }
                recoveryJourney(flying, repair, false, false);
            }
    }
    private static SteeringProgram followingProgram() {
        var limits = new SteeringRecipe.Limits(128, 8192, 4096, 2048);
        try (var builder = SteeringProgram.builder(new SteeringProgram.Limits(
                 new SteeringGuard.Limits(1, 1, 1), 8192, 2, 8192, 8192, 8192, 32768));
             var ground = SteeringRecipe.builder(limits)
                              .linear("rgn.seek")
                              .normalVelocity()
                              .build()
                              .recipe()
                              .orElseThrow();
             var air =
                 SteeringRecipe.builder(limits).linear("rgn.seek").build().recipe().orElseThrow()) {
            return builder
                .when(SteeringGuard.test(new Steering.Condition(Steering.SupportCondition.PRESENT,
                                                                OptionalDouble.empty())),
                      ground)
                .otherwise(air)
                .build()
                .program()
                .orElseThrow();
        }
    }

    private static final class ProgramHost implements PathFollowing.ProgramCallbacks {
        private final boolean flying, stale;
        private int calls;
        private SteeringProgram.Acquisition expired;
        private RuntimeException failure;

        ProgramHost(boolean flying, boolean stale) {
            this.flying = flying;
            this.stale = stale;
        }

        @Override
        public Revision frame() {
            return new Revision(99, 1);
        }

        @Override
        public PathFollowing.ProgramObservation acquire(PathFollowing.ProgramQuery query,
                                                        SteeringProgram.Acquisition selected) {
            ++calls;
            expired = selected;
            if (failure != null)
                throw failure;
            var recipe = selected.recipe();
            require(selected.branch() == (flying ? 1 : 0) && recipe.normalVelocity() != flying &&
                        query.epoch().time() == query.observed().time() &&
                        query.epoch().frame().equals(frame()) && selected.consume(2),
                    "selected recipe and observed guide query reach Java under the grant");
            var value = new Steering.ExtendedComposition(
                new Steering.Composition(new Steering.Target(query.guidePoint(), null), null, null,
                                         null, null),
                null, null, null, OptionalDouble.of(2),
                flying ? null : new Steering.NormalVelocity(new Vec3(0, 1, 0), 0, query.epoch()),
                null, null, null,
                new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
            var observed = query.observed();
            return new PathFollowing.ProgramObservation(
                SteeringProgram.Observation.ready(value), observed.body(), observed.source(),
                observed.version() + (stale ? 1 : 0), query.epoch());
        }
    }

    private static PathFollowing.Request programRequest(PathFollowing.Guide guide, ProgramHost host,
                                                        long bytes) {
        return programRequest(guide, host, bytes, new Revision(45, 1));
    }

    private static PathFollowing.Request programRequest(PathFollowing.Guide guide, ProgramHost host,
                                                        long bytes, Revision execution) {
        var request = followRequest(guide);
        return new PathFollowing.Request(request.permissions(), request.policy(), execution,
                                         request.maximumPermissionBytes(),
                                         request.maximumWireBytes(), request.work(),
                                         Optional.of(new PathFollowing.ProgramSource(host, bytes)));
    }

    private static void programSource() {
        for (boolean flying : List.of(false, true)) {
            var host = new Host();
            host.upperVolumeBlocked = flying;
            var observed = new ProgramHost(flying, false);
            try (var context = context(flying, host, LIMITS); var program = followingProgram();
                 var builder = chainBuilder(flying, chainSettings(), List.of(1., .5, 0.), false,
                                            false, program);
                 var profile = builder.resolve(new Revision(201, 1));
                 var request = chainedRequest(context, host, flying, profile)) {
                program.close();
                if (flying) {
                    request.planning(world(flying, host));
                    try (var session = request.openSession(REVISIONS, WORK)) {
                        ready(session);
                        var guide = session.followingGuide().orElseThrow();
                        var admitted = session.follow(programRequest(guide, observed, 8192));
                        require(admitted.committed() && observed.calls == 0,
                                "session retains callback without eager acquisition");
                        var refused = new ProgramHost(flying, false);
                        require(!session.follow(programRequest(guide, refused, 8192)).committed() &&
                                    refused.calls == 0,
                                "refused admission preserves the active callback");
                        var physical = new ExecutionDriver(42, WORLD, initial(flying));
                        drive(session.execution(), physical);
                        int retiredCalls = observed.calls;
                        var states = new long[32];
                        var path = session.copyPath(states, 4096);
                        require(path.status() == Status.READY && path.states() >= 4,
                                "canonical path retains a second editable departure");
                        var moved = session.reanchor(new NavigationSession.Departure(
                            path.source(), path.graph(), path.request(), new Revision(22, 2),
                            states[1], WORK));
                        require(moved.committed(), "settled authority allows a fresh departure");
                        var report = session.report().plan();
                        for (int tick = 0; tick < 10000 && report.status() == Status.PLANNING;
                             ++tick)
                            report = session.advance(64).plan();
                        require(report.status() == Status.READY && report.phases() >= 2,
                                "replacement guide contains an editable junction");
                        var start = session.phase(0).orElseThrow().initial();
                        var fresh = new ProgramHost(flying, false);
                        var replacement =
                            session.follow(programRequest(session.followingGuide().orElseThrow(),
                                                          fresh, 8192, new Revision(45, 2)));
                        require(replacement.committed(), "replacement source is admitted");
                        var next = new ExecutionDriver(42, WORLD, start);
                        next.current =
                            new Observation(42, WORLD, physical.current.version() + 1,
                                            physical.current.time(), start, Optional.empty());
                        drive(session.execution(), next);
                        require(fresh.calls > 0 && observed.calls == retiredCalls,
                                "only the replacement source is called after the new admission");
                    }
                } else {
                    try (var plan = request.open(REQUEST, WORK)) {
                        ready(plan);
                        var guide = plan.followingGuide().orElseThrow();
                        require(!plan.follow(followRequest(guide)).committed(),
                                "multi-axis program requires the host observations");
                        var admitted = plan.follow(programRequest(guide, observed, 8192));
                        require(admitted.committed() && observed.calls == 0,
                                "plan retains callback without eager acquisition");
                        drive(admitted.execution().orElseThrow(),
                              new ExecutionDriver(42, WORLD, initial(flying)));
                    }
                }
                require(observed.calls > 0, "the followed route used the retained callback");
                try {
                    observed.expired.branch();
                    throw new AssertionError("expired branch acquisition is still usable");
                } catch (IllegalStateException expected) {
                }
            }
        }
        for (var failure : List.of(Status.MEMORY_LIMIT, Status.STALE, Status.CALLBACK_FAILURE)) {
            var host = new Host();
            var observations = new ProgramHost(false, failure == Status.STALE);
            if (failure == Status.CALLBACK_FAILURE)
                observations.failure = new IllegalStateException("guide observation failed");
            try (var context = context(false, host, LIMITS); var program = followingProgram();
                 var builder = chainBuilder(false, chainSettings(), List.of(1., .5, 0.), false,
                                            false, program);
                 var profile = builder.resolve(new Revision(201, 1));
                 var request = chainedRequest(context, host, false, profile);
                 var plan = request.open(REQUEST, WORK)) {
                ready(plan);
                var admitted =
                    plan.follow(programRequest(plan.followingGuide().orElseThrow(), observations,
                                               failure == Status.MEMORY_LIMIT ? 0 : 8192));
                require(admitted.committed(), "observation limits apply during acquisition");
                var execution = admitted.execution().orElseThrow();
                var driver = new ExecutionDriver(42, WORLD, initial(false));
                try {
                    var proposal = execution.propose(driver.current, .125);
                    require(proposal.command().isEmpty() &&
                                proposal.report().authority() == MovementExecution.Authority.FREE &&
                                proposal.report().movement() == failure &&
                                failure != Status.CALLBACK_FAILURE,
                            "stale or oversized observations publish no command " + proposal);
                } catch (MovementExecution.ExecutionException error) {
                    require(failure == Status.CALLBACK_FAILURE && error.status() == failure &&
                                error.getCause() == observations.failure &&
                                execution.report().authority() == MovementExecution.Authority.FREE,
                            "callback cause and lack of physical authority are preserved");
                }
            }
        }
    }
    static void recoverAndStop(MovementExecution execution, ExecutionDriver physical, Action action,
                               boolean retarget) {
        var begin = execution.propose(physical.current, .125).command().orElseThrow();
        execution.acknowledge(physical.apply(begin, references(execution, begin)));
        var advance = execution.propose(physical.current, .125).command().orElseThrow();
        require(advance.kind() == MovementExecution.CommandKind.ADVANCE,
                "motion begins before the disturbance");
        execution.acknowledge(physical.apply(advance, references(execution, advance)));
        require(physical.current.state().velocity().x() > 0,
                "observed moving body must brake after the disturbance");
        var observed = physical.current;
        var before = observed.state();
        physical.current = new Observation(
            observed.body(), observed.source(), observed.version() + 1, observed.time(),
            new State(new Vec3(before.position().x() + (retarget ? .05 : 1), before.position().y(),
                               before.position().z()),
                      before.velocity(), before.support(), before.hostState()),
            observed.owner());
        if (action == Action.WAIT_FOR_OBSERVATION)
            physical.revise();
        var proposal = execution.propose(physical.current, .125);
        if (retarget) {
            var replacement = proposal.command().orElseThrow();
            require(replacement.kind() == MovementExecution.CommandKind.RETARGET &&
                        proposal.report().recovery().orElseThrow().action() == Action.REJOIN_PATH,
                    "native supported model proposes same-authority retarget");
            var declined = physical.apply(replacement, null);
            require(declined.movement() == Status.UNSUPPORTED,
                    "test actuator explicitly lacks retarget capability");
            execution.acknowledge(declined);
        } else
            require(proposal.command().isEmpty(), "deviation/stale first requests interruption");
        var report = execution.report();
        require(report.recovery().orElseThrow().action() == action &&
                    !report.recovery().orElseThrow().stopObserved(),
                "decision is not an applied stop");
        var originalIssue = report.issue();
        var originalMovement = report.movement();
        require(originalIssue == (retarget || action == Action.WAIT_FOR_OBSERVATION
                                      ? MovementExecution.Issue.MOVEMENT_FAILURE
                                      : MovementExecution.Issue.DEVIATION) &&
                    originalMovement == (retarget ? Status.UNSUPPORTED
                                         : action == Action.WAIT_FOR_OBSERVATION ? Status.STALE
                                                                                 : Status.READY),
                "native original cause agrees with the failed capability/source/deviation");
        var interruption = execution.propose(physical.current, .125).command().orElseThrow();
        require(interruption.kind() == MovementExecution.CommandKind.INTERRUPT,
                "same authority prepares physical stop");
        var unknown = new MovementExecution.Receipt(
            interruption.execution(), interruption.sequence(),
            MovementExecution.Disposition.UNKNOWN, MovementExecution.Issue.OUTCOME_UNKNOWN,
            Status.READY, Optional.empty());
        report = execution.acknowledge(unknown);
        require(report.authority() == MovementExecution.Authority.UNKNOWN &&
                    report.pendingSequence() == interruption.sequence() &&
                    report.issue() == originalIssue && report.movement() == originalMovement &&
                    !report.recovery().orElseThrow().stopObserved() &&
                    report.recovery().orElseThrow().action() == action,
                "unknown receipt keeps unresolved authority and intent");
        require(execution.propose(physical.current, .125).command().isEmpty(),
                "unknown command is not resubmitted");
        report = execution.acknowledge(physical.apply(interruption, null));
        require(report.phase() == MovementExecution.Phase.INTERRUPTED &&
                    report.recovery().orElseThrow().stopObserved() &&
                    report.recovery().orElseThrow().action() == action &&
                    physical.current.owner().isEmpty(),
                "only actual applied stop proves stopObserved");
        require(report.issue() == originalIssue && report.movement() == originalMovement,
                "original problem survives stop");
    }
    private static void recoveryJourney(boolean flying, boolean repair, boolean stale,
                                        boolean retarget) {
        var host = new Host();
        try (var context = context(flying, host, LIMITS);
             var builder =
                 chainBuilder(flying, chainSettings(), List.of(1., .5, 0.), retarget, true);
             var root = builder.resolve(new Revision(201, 1));
             var request = chainedRequest(context, host, flying, root)) {
            var physical = new ExecutionDriver(42, WORLD, initial(flying));
            var action = stale ? Action.WAIT_FOR_OBSERVATION : Action.STOP_THEN_REPLAN;
            if (repair) {
                request.planning(world(flying, host));
                try (var session = request.openSession(REVISIONS, WORK)) {
                    ready(session);
                    var admitted =
                        session.follow(followRequest(session.followingGuide().orElseThrow()));
                    require(admitted.committed(), "recovery session admitted");
                    recoverAndStop(session.execution(), physical, action, retarget);
                }
            } else {
                try (var plan = request.open(REQUEST, WORK)) {
                    ready(plan);
                    var admitted = plan.follow(followRequest(plan.followingGuide().orElseThrow()));
                    require(admitted.committed(), "recovery static admitted");
                    recoverAndStop(admitted.execution().orElseThrow(), physical, action, retarget);
                }
            }
        }
    }
    private static ProfileComposition.Report compose(ProfileComposition.Settings settings) {
        try (var builder = chainBuilder(false, settings);
             var root = builder.resolve(new Revision(201, 1))) {
            return root.compositionReport().orElseThrow();
        }
    }
    private static void chainResources() {
        var report = compose(chainSettings());
        long work = report.work(), wire = report.wireBytes(), bytes = report.staging().peakBytes();
        compose(chainSettings(work, wire, 3, bytes));
        refused(Status.WORK_LIMIT, () -> compose(chainSettings(work - 1, wire, 3, bytes)));
        refused(Status.MEMORY_LIMIT, () -> compose(chainSettings(work, wire - 1, 3, bytes)));
        refused(Status.MEMORY_LIMIT, () -> compose(chainSettings(work, wire, 3, bytes - 1)));
        refused(Status.MEMORY_LIMIT, () -> compose(chainSettings(work, wire, 2, bytes)));
        refused(Status.MEMORY_LIMIT, () -> compose(chainSettings(work, wire, 0, bytes)));
        System.out.println("following/recovery boundaries: work=" + work + " wire=" + wire +
                           " staging=" + bytes);
    }
    private static void chainEpochs() {
        for (boolean flying : new boolean[] {false, true}) {
            recoveryJourney(flying, false, true, false);
            recoveryJourney(flying, false, false, true);
        }
        try (var builder = chainBuilder(false, chainSettings())) {
            builder.configuration(NavigationSections.builder()
                                      .execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536))
                                      .build(),
                                  new NavigationProfile.ConfigurationLimits(128, 3, 65536));
            refused(Status.INVALID, () -> builder.resolve(new Revision(201, 1)));
            try {
                builder.resolve(new Revision(201, 1));
                throw new AssertionError("consumed builder accepted");
            } catch (IllegalStateException expected) {
            }
        }
        try (var builder = chainBuilder(false, chainSettings())) {
            builder.execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536));
            throw new AssertionError("duplicate execution accepted");
        } catch (IllegalStateException expected) {
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "values" -> values();
        case "ownership" -> ownership();
        case "journeys" -> journeys();
        case "resources" -> resources();
        case "epochs" -> epochs();
        case "chain-values" -> chainValues();
        case "chain-ownership" -> chainOwnership();
        case "chain-journeys" -> chainJourneys();
        case "chain-resources" -> chainResources();
        case "chain-epochs" -> chainEpochs();
        case "programSource" -> programSource();
        default -> throw new AssertionError("Unknown context category");
        }
        System.out.println("PASS fluent native context " + category);
    }
}
