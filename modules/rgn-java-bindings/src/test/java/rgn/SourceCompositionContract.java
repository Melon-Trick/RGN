// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.support.QueryContext;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.LinkedList;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.Set;
import java.util.concurrent.FutureTask;
import java.util.function.Consumer;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.Contact;
import rgn.movement.GravityTransfer;
import rgn.movement.GravityTransfer.Interval;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.HostMovementModel.Program;
import rgn.movement.MovementModel.Request;
import rgn.movement.HostMovementModel.Result;
import rgn.movement.MovementModel.Sample;
import rgn.navigation.profile.NavigationProfile.CatalogueMove;
import rgn.navigation.profile.NavigationProfile.HostedMove;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.SessionRevisions;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.context.DestinationRanking;
import rgn.navigation.context.DestinationRanking.Eligibility;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationContext.CreationException;
import rgn.navigation.context.NavigationContext.GeometryLimits;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationSourceComposition.Ground;
import rgn.navigation.context.NavigationSourceComposition.Port;
import rgn.navigation.context.NavigationSourceComposition.SelectionBudget;
import rgn.navigation.context.NavigationSourceComposition.SelectionMode;
import rgn.navigation.context.NavigationSourceComposition.Transfer;
import rgn.navigation.context.NavigationSourceComposition.Volume;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.NamedMove;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Real native contexts through JNI; geometry/policies and execution remain host-owned. */
public final class SourceCompositionContract {
    private static final long HOST_PROGRAM = 812;
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final long WORK = 10000000;
    static final NavigationContext.Limits LIMITS =
        new NavigationContext.Limits(16, 16, 16, 1 << 20, WORK, 65536, 65536);
    private static final NavigationSourceComposition.Limits SOURCE_LIMITS =
        new NavigationSourceComposition.Limits(16, 16, 16, 1024, 1 << 23, 1 << 23);
    private static final SelectionBudget SELECTION = new SelectionBudget(WORK, LIMITS.inputBytes());
    private static final SessionRevisions REVISIONS =
        new SessionRevisions(new Revision(23, 1), new Revision(24, 1), REQUEST);
    static State floor(double x, long support) {
        return new State(new Vec3(x, .5, 0), ZERO, OptionalLong.of(support), 0);
    }
    private static State air(double x) {
        return new State(new Vec3(x, 1, 2), ZERO, OptionalLong.empty(), 0);
    }
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    private static void refuses(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected " + status);
        } catch (PlanningException error) {
            require(error.report().status() == status, error.toString());
        } catch (CreationException error) {
            require(error.report().status() == status, error.toString());
        }
    }
    static final class Host
        implements GroundSamplingProvider, VolumeHost.Classifier, MovementValidator {
        long acquisitions, samples, classifications, body42, body43;
        boolean blocked, tooMany, invalidPolicy, rejectVelocityChange;
        boolean sawVelocityChange, sawHostProgram;
        Status acquireStatus = Status.READY;
        RuntimeException acquireError, sampleError;
        Runnable reenter;
        public Acquisition acquire(long body, long available) {
            ++acquisitions;
            if (reenter != null) {
                var action = reenter;
                reenter = null;
                action.run();
            }
            if (acquireError != null)
                throw acquireError;
            return new Acquisition(acquireStatus, new Revision(body, invalidPolicy ? 0 : 1), 1);
        }
        public Samples sample(long body, Revision policy, int polygon, Vec3 point, long capacity,
                              long available) {
            ++samples;
            require(policy.equals(new Revision(body, 1)) && capacity == 2,
                    "body-bound policy and capacity");
            if (body == 42)
                ++body42;
            else if (body == 43)
                ++body43;
            else
                throw new AssertionError("body");
            if (sampleError != null)
                throw sampleError;
            var first = new State(new Vec3(point.x(), .5, point.z()), ZERO,
                                  OptionalLong.of(point.x() < 8 ? 1 : 2), 0);
            var second = new State(first.position(), new Vec3(.1, 0, 0), first.support(), 0);
            return new Samples(Status.READY,
                               tooMany ? List.of(first, second, first) : List.of(first, second), 1);
        }
        public VolumeHost.Classification classify(Bounds bounds, long available) {
            ++classifications;
            require(bounds.minimum().equals(ZERO) && bounds.maximum().equals(new Vec3(16, 4, 4)),
                    "local classifier");
            return new VolumeHost.Classification(Status.READY, VolumeHost.Region.FREE, 1);
        }
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long available) {
            require(body == 42 || body == 43, "host body");
            long model = phase.model().identity();
            if (model == 3)
                return new Validation(phase.initial().support().equals(phase.terminal().support())
                                          ? Status.READY
                                          : Status.COLLISION,
                                      1);
            if (model == 5) {
                require(phase.initial().support().isEmpty() && bounds.minimum().y() >= 2,
                        "world Volume physics");
                return new Validation(Status.READY, 1);
            }
            require(model == 4, "transfer model");
            sawHostProgram |= phase.extension() == HOST_PROGRAM;
            if (phase.initialVelocityChange().y() > 0) {
                sawVelocityChange = true;
                if (rejectVelocityChange)
                    return new Validation(Status.COLLISION, 1);
            }
            return new Validation(phase.initial().support().isPresent() &&
                                          (body == 43 || blocked) &&
                                          phase.initial().position().x() < 4
                                      ? Status.COLLISION
                                      : Status.READY,
                                  1);
        }
    }
    static NavigationSourceComposition setup(Host host) {
        var triangles =
            List.of(new Triangle(new Vec3(0, 0, -3), new Vec3(0, 0, 3), new Vec3(6, 0, 3)),
                    new Triangle(new Vec3(0, 0, -3), new Vec3(6, 0, 3), new Vec3(6, 0, -3)),
                    new Triangle(new Vec3(12, 0, -3), new Vec3(12, 0, 3), new Vec3(18, 0, 3)),
                    new Triangle(new Vec3(12, 0, -3), new Vec3(18, 0, 3), new Vec3(18, 0, -3)));
        var mesh = new GroundRequest.Mesh(triangles, ZERO, GroundRequest.Up.POSITIVE_Y,
                                          new Bounds(new Vec3(-1, -1, -4), new Vec3(19, 4, 4)), .5,
                                          .125, 1, .125, .25, 1e-5, 45, 1.3F, 12, 0, 0, 6);
        var g = new Ground(
            new NavigationContext.Ground(WORLD, mesh, new GroundSource(2, 1, 256, 1 << 22),
                                         new GeometryLimits(1 << 24, 1 << 22, 1 << 20)),
            host, new GroundSamplingProvider.Limits(2, 2 * NativeContext.controls().stateBytes()),
            List.of("surface"));
        var v = new Volume(new NavigationContext.Volume(
                               new Revision(8, 1),
                               new VolumeRequest.Domain(new Vec3(0, 2, -2),
                                                        new Bounds(ZERO, new Vec3(16, 4, 4)), 3),
                               List.of(new VolumeRequest.Variant(ZERO, 0)),
                               new VolumeSource(1 << 22, 1 << 22, 128),
                               new GeometryLimits(1 << 20, 1 << 20, 1024)),
                           host, List.of("space"), Optional.empty());
        return new NavigationSourceComposition(
            Optional.of(g), Optional.of(v),
            new ArrayList<>(
                List.of(new Port(Domain.GROUND, floor(3, 1)), new Port(Domain.VOLUME, air(3)),
                        new Port(Domain.GROUND, floor(5, 1)), new Port(Domain.VOLUME, air(5)),
                        new Port(Domain.VOLUME, air(13)), new Port(Domain.GROUND, floor(13, 2)))),
            new ArrayList<>(List.of(new Transfer(0, 1, "transfer", 2),
                                    new Transfer(2, 3, "transfer", 2),
                                    new Transfer(4, 5, "transfer", 2))),
            Domain.GROUND, Domain.GROUND, SOURCE_LIMITS);
    }
    private static NavigationProfile profile(long body, Optional<GravityTransfer> gravity) {
        return profile(body, gravity, null);
    }
    private static NavigationProfile profile(long body, Optional<GravityTransfer> gravity,
                                             HostMovementModel model) {
        return profile(body, gravity, model, null);
    }
    private static NavigationProfile profile(long body, Optional<GravityTransfer> gravity,
                                             HostMovementModel model,
                                             Consumer<NavigationProfile.Builder> sections) {
        return profile(body, gravity, model, sections, null);
    }
    static NavigationProfile profile(long body, Optional<GravityTransfer> gravity,
                                     HostMovementModel model,
                                     Consumer<NavigationProfile.Builder> sections,
                                     String repairKey) {
        return profile(body, gravity, model, sections, repairKey, true);
    }
    static NavigationProfile profile(long body, Optional<GravityTransfer> gravity,
                                     HostMovementModel model,
                                     Consumer<NavigationProfile.Builder> sections, String repairKey,
                                     boolean defaultRepair) {
        var keys = List.of("surface", "space", "transfer");
        var moves = new ArrayList<CatalogueMove>();
        for (int i = 0; i < 3; ++i) {
            if (i == 2 && model != null) {
                moves.add(new HostedMove(keys.get(i), model, 0, 2));
                continue;
            }
            moves.add(new NamedMove(
                keys.get(i),
                new CubicMovement(new Revision(i == 0   ? 3
                                               : i == 1 ? 5
                                                        : 4,
                                               1),
                                  40, 100, 20, 2,
                                  i == 0   ? 3
                                  : i == 1 ? 12
                                           : 0,
                                  2, 1, 0, 0, MovementMetric.SPATIAL,
                                  i == 0 ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT,
                                  i == 0   ? EndpointSupport.REQUIRED
                                  : i == 1 ? EndpointSupport.FORBIDDEN
                                           : EndpointSupport.ANY),
                OptionalDouble.of(100), false, i == 2 ? gravity : Optional.empty()));
        }
        var version = new Revision(200, body == 43 ? 2 : 1);
        var catalogue = new Revision(201, 1);
        var setup = new NavigationProfile.SetupLimits(WORK, 8192, 3, 64, 8192, 8192);
        var repair =
            new RepairSettings(new Revision(202, 1), IncrementalStrategy.LPA_STAR, 1 << 24, 1024);
        var composition =
            sections == null && repairKey == null
                ? null
                : new ProfileComposition.Settings(
                      new ProfileComposition.Revisions(new Revision(199, 1), version,
                                                       new Revision(203, 1)),
                      setup, new ProfileComposition.CaptureLimits(256, 8, 8, 16, 16, 8192),
                      new ProfileComposition.StagingLimits(256, 8, 8192, 8), 128, 8192, 8, 65536);
        try (var builder = composition == null ? NavigationProfile.profile()
                                               : NavigationProfile.profile(composition)) {
            builder.movements(moves, keys)
                .routing(body == 43 ? SearchStrategy.DIJKSTRA : SearchStrategy.A_STAR)
                .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .125))
                .limits(new NavigationProfile.Limits(4096, 8192, 1 << 24, 1 << 20, 1 << 20, 128,
                                                     1 << 20, 1 << 20, 65536));
            if (composition == null)
                return builder.repair(repair).resolve(version, catalogue, setup);
            if (sections != null)
                sections.accept(builder);
            if (repairKey == null && defaultRepair)
                builder.routing().repair(repair);
            else if (repairKey != null)
                builder.routing().repair(repairKey, 1 << 24, 1024, new Revision(202, 1));
            return builder.resolve(catalogue);
        }
    }
    private static AgentPlanRequest request(NavigationContext context, Host host, long body,
                                            boolean repair) {
        return request(context, host, body, repair, Optional.empty());
    }
    private static AgentPlanRequest request(NavigationContext context, Host host, long body,
                                            boolean repair, Optional<GravityTransfer> gravity) {
        return request(context, host, body, repair, gravity, null);
    }
    private static AgentPlanRequest request(NavigationContext context, Host host, long body,
                                            boolean repair, Optional<GravityTransfer> gravity,
                                            HostMovementModel model) {
        return request(context, host, body, repair, gravity, model, null);
    }
    static AgentPlanRequest request(NavigationContext context, Host host, long body, boolean repair,
                                    Optional<GravityTransfer> gravity, HostMovementModel model,
                                    String strategy) {
        var request = context.agent(body, new AgentPlanRequest.Limits(4096));
        try (var profile =
                 profile(body, gravity, model,
                         strategy == null ? null : builder
                         -> builder.routing().search(
                             strategy, new NavigationRequest.Search(4096, 8192, 1 << 24)))) {
            request.usingProfile(profile)
                .in(new World(WORLD, new Vec3(0, -10, 0), host))
                .from(floor(1, 1))
                .goal(floor(15, 2));
            if (repair)
                request.planning(new World(WORLD, new Vec3(0, -10, 0), new Host()));
        }
        return request;
    }
    static NavigationPlan.Report ready(NavigationPlan plan) {
        var report = plan.report();
        for (int i = 0; report.status() == Status.PLANNING && i < 10000; ++i)
            report = plan.advance(64);
        require(report.status() == Status.READY, report.toString());
        return report;
    }
    static NavigationPlan.Report ready(NavigationSession session) {
        var report = session.report().plan();
        for (int i = 0; report.status() == Status.PLANNING && i < 10000; ++i)
            report = session.advance(64).plan();
        require(report.status() == Status.READY, report.toString());
        return report;
    }
    private static void journeys(Optional<GravityTransfer> gravity) { journeys(gravity, null); }
    static void selectedRegistryJourneys(SearchRegistry search) {
        journeys(Optional.empty(), search);
    }
    static void selectedRegistryJourneys(SearchRegistry search, String strategy) {
        journeys(Optional.empty(), search, strategy);
    }
    static void selectedRegistryLayerJourneys(SearchRegistry search,
                                              Consumer<NavigationProfile.Builder> layers,
                                              boolean requestOverride) {
        var host = new Host();
        try (var context = NavigationContext.composition(setup(host), LIMITS, search)) {
            for (long body = 42; body < 44; ++body) {
                try (var root = profile(body, Optional.of(gravityTransfer()), null, layers);
                     var selected = root.forRequest(
                         new NavigationRequest(new Revision(210, 1),
                                               Optional.of(new Revision(211, 1)), Optional.empty(),
                                               OptionalLong.empty()),
                         requestOverride
                             ? NavigationSections.builder().strategy("host.request").build()
                             : NavigationSections.builder().build(),
                         SectionRequestContract.LIMITS);
                     var request = context.agent(body, new AgentPlanRequest.Limits(4096))) {
                    request.usingProfile(selected)
                        .in(new World(WORLD, new Vec3(0, -10, 0), host))
                        .from(floor(1, 1))
                        .goal(floor(15, 2));
                    try (var plan = request.open(REQUEST, WORK)) {
                        ready(plan);
                        drive(plan, body);
                    }
                }
            }
            require(
                host.body42 > 0 && host.body43 > 0 && host.acquisitions == 2 &&
                    host.sawVelocityChange,
                "layered search preserves gravity transfers, body-dependent physics and receipts");
        }
    }
    static void selectedRegistryLayerExtensions(SearchRegistry search,
                                                Consumer<NavigationProfile.Builder> layers) {
        var callbacks = new TransferModel(HostFailure.NONE);
        var host = new Host();
        try (var model = HostMovementModel.create(new Revision(4, 2), false, 4096, callbacks);
             var program = chainProgram();
             var context = NavigationContext.composition(setup(host), LIMITS, search);
             var profile = profile(42, Optional.empty(), model, builder -> {
                 layers.accept(builder);
                 builder.routing()
                     .domains(Domain.GROUND, Domain.VOLUME)
                     .end()
                     .steering(new NavigationSections.SteeringSettings(
                         ProfileSteeringContract.steeringSettings(false), 4, 65536,
                         new Steering.CompositionSettings(OptionalDouble.empty(),
                                                          OptionalDouble.empty()),
                         Optional.empty()))
                     .program(program)
                     .end()
                     .following(new ProfileFollowing.Parameters(
                         1, 64, new ProfileFollowing.Limits(2, 4, 8, 3, 128, 65536, 65536),
                         Optional.empty()))
                     .useSteeringProgram()
                     .weights(List.of(1., .5, 0.))
                     .end();
             }); var request = context.agent(42, new AgentPlanRequest.Limits(4096))) {
            verifyChainProgram(profile);
            request.usingProfile(profile)
                .in(new World(WORLD, new Vec3(0, -10, 0), host))
                .from(floor(1, 1))
                .goal(floor(15, 2));
            try (var plan = request.open(REQUEST, WORK)) {
                ready(plan);
                var guide = plan.followingGuide().orElseThrow();
                var air = new ArrayList<Long>();
                var fixed = new ArrayList<Long>();
                for (long i = 0; i < guide.phaseCount(); ++i) {
                    if (plan.phase(i).orElseThrow().model().identity() == 5)
                        air.add(i);
                    if (i > 0)
                        fixed.add(i);
                }
                var admission = plan.follow(
                    followRequest(guide, new GuidePermissions(air, fixed), 1, new Revision(45, 1)));
                require(admission.committed(), admission.toString());
                require(
                    drive(admission.execution().orElseThrow(), 42) > 0 && host.sawHostProgram &&
                        callbacks.advances > 0,
                    "search keys retain hosted models, domain policies and steering program layers");
            }
        }
    }
    static void selectedRegistryRefusal(SearchRegistry search, String key, Throwable expected) {
        var host = new Host();
        try (var context = NavigationContext.composition(setup(host), LIMITS, search);
             var profile = profile(42, Optional.empty(), null,
                                   builder
                                   -> builder.routing().search(
                                       key, new NavigationRequest.Search(1024, 2048, 1 << 22)));
             var request = context.agent(42, new AgentPlanRequest.Limits(4096))) {
            request.usingProfile(profile)
                .in(new World(WORLD, new Vec3(0, -10, 0), host))
                .from(floor(1, 1))
                .goal(floor(15, 2));
            try (var plan = request.open(REQUEST, WORK)) {
                try {
                    ready(plan);
                    throw new AssertionError("Missing custom composition failure");
                } catch (PlanningException error) {
                    require(error.report().status() == Status.CALLBACK_FAILURE &&
                                error.getCause() == expected,
                            "composition uses selected factory and its own diagnostic");
                }
            }
        }
    }
    private static void journeys(Optional<GravityTransfer> gravity, SearchRegistry search) {
        journeys(gravity, search, null);
    }
    private static void journeys(Optional<GravityTransfer> gravity, SearchRegistry search,
                                 String strategy) {
        var host = new Host();
        var setup = setup(host);
        try (var context = search == null ? NavigationContext.composition(setup, LIMITS)
                                          : NavigationContext.composition(setup, LIMITS, search)) {
            if (search != null) {
                try {
                    search.close();
                    throw new AssertionError("Composition did not retain registry");
                } catch (SearchException error) {
                    require(error.status() == Status.AUTHORITY_UNRESOLVED,
                            "captured registry retained");
                }
            }
            long classifications = host.classifications;
            setup.ports().clear();
            setup.transfers().clear();
            for (long body = 42; body < 44; ++body) {
                try (var request = request(context, host, body, false, gravity, null, strategy);
                     var plan = request.open(REQUEST, WORK)) {
                    var report = ready(plan);
                    var stats = plan.sourceComposition().orElseThrow();
                    require(stats.ports() == 6 && stats.transfers() == 3, "native general capture");
                    int departures = 0;
                    for (long i = 0; i < report.phases(); ++i) {
                        var phase = plan.phase(i).orElseThrow();
                        if (phase.model().identity() == 4 &&
                            phase.initial().support().isPresent()) {
                            ++departures;
                            double departureChange = gravity.isPresent() ? 11.25 : 0;
                            double arrivalChange = gravity.isPresent() ? 8.75 : 0;
                            require(phase.initialVelocityChange().y() == departureChange &&
                                        phase.terminalVelocityChange().y() == arrivalChange &&
                                        phase.initial().velocity().y() == 0 &&
                                        phase.terminal().velocity().y() == 0,
                                    "native effects preserve canonical endpoint velocities");
                            require(phase.initial().position().x() == (body == 42 ? 3 : 5),
                                    "body changes feasible transfer");
                        }
                    }
                    require(departures == 1 && host.classifications == classifications,
                            "shared geometry");
                    drive(plan, body);
                }
            }
            require(host.sawVelocityChange == gravity.isPresent(), "validator sees phase effects");
            require(host.body42 > 0 && host.body43 > 0 && host.acquisitions == 2,
                    "isolated policy per body");
        }
    }
    static int drive(NavigationPlan plan, long body) {
        return drive(plan.admit(new Revision(45, 1)), body);
    }
    static int drive(MovementExecution execution, long body) {
        int hostedCommands = 0;
        var driver = new ExecutionDriver(body, WORLD, floor(1, 1));
        MovementExecution.Report executed = null;
        for (int tick = 0; tick < 1000; ++tick) {
            var command = execution.propose(driver.current, .125).command().orElseThrow();
            if (command.phase().extension() == HOST_PROGRAM)
                ++hostedCommands;
            var receipt = driver.apply(command, ExecutionDriver.references(execution, command),
                                       SourceCompositionContract::observeContact);
            executed = execution.acknowledge(receipt);
            if (executed.phase() == MovementExecution.Phase.COMPLETED)
                break;
        }
        require(executed != null && executed.phase() == MovementExecution.Phase.COMPLETED &&
                    executed.authority() == Authority.FREE,
                "observed full journey");
        return hostedCommands;
    }

    static State observeContact(State state) {
        var support = Math.abs(state.position().y() - .5) < 1e-6
                          ? OptionalLong.of(state.position().x() < 8 ? 1 : 2)
                          : OptionalLong.empty();
        return new State(state.position(), state.velocity(), support, state.hostState());
    }

    enum HostFailure { NONE, THROW, WORK, BOUNDS }

    static final class TransferModel implements HostMovementModel.Callbacks {
        private final HostFailure failure;
        int predictions, samples, enclosures, advances;
        Runnable duringPrediction;

        TransferModel(HostFailure failure) { this.failure = failure; }

        public Result<Program> predict(Request request, Vec3 gravity, QueryContext available) {
            ++predictions;
            require(request.body() == 42 && gravity.equals(new Vec3(0, -10, 0)),
                    "body and gravity arrive at the model");
            if (duringPrediction != null)
                duringPrediction.run();
            if (failure == HostFailure.THROW)
                throw new IllegalArgumentException("host prediction failed");
            long work = failure == HostFailure.WORK ? available.remainingWork() + 1 : 1;
            return ExecutionDriver.modelResult(
                available, Status.READY,
                new Program(ZERO, ZERO, 3, 7, Contact.ENDPOINT_SUPPORT, HOST_PROGRAM), work);
        }

        private static void checkCandidate(Candidate candidate) {
            require(candidate.source().equals(WORLD) && candidate.body() == 42 &&
                        candidate.priority() == 7 &&
                        candidate.phase().extension() == HOST_PROGRAM &&
                        candidate.phase().model().equals(new Revision(4, 2)),
                    "model receives its program, body and coherent revisions");
        }

        private static Vec3 interpolate(Vec3 from, Vec3 to, double factor) {
            return new Vec3(from.x() + (to.x() - from.x()) * factor,
                            from.y() + (to.y() - from.y()) * factor,
                            from.z() + (to.z() - from.z()) * factor);
        }

        public Result<Sample> sample(Candidate candidate, double elapsed, QueryContext available) {
            ++samples;
            checkCandidate(candidate);
            var phase = candidate.phase();
            var from = phase.initial().position();
            var to = phase.terminal().position();
            double t = elapsed / phase.duration();
            var position = interpolate(from, to, t * t * (3 - 2 * t));
            var delta = new Vec3(to.x() - from.x(), to.y() - from.y(), to.z() - from.z());
            var velocity = interpolate(ZERO, delta, 6 * t * (1 - t) / phase.duration());
            var acceleration =
                interpolate(ZERO, delta, 6 * (1 - 2 * t) / (phase.duration() * phase.duration()));
            return ExecutionDriver.modelResult(
                available, Status.READY,
                new Sample(new State(position, velocity, OptionalLong.empty(), 0), acceleration,
                           false),
                1);
        }

        public Result<Bounds> bounds(Candidate candidate, double begin, double end,
                                     QueryContext available) {
            ++enclosures;
            checkCandidate(candidate);
            var a = candidate.phase().initial().position();
            var b = candidate.phase().terminal().position();
            var minimum =
                new Vec3(Math.min(a.x(), b.x()), Math.min(a.y(), b.y()), Math.min(a.z(), b.z()));
            var maximum =
                new Vec3(Math.max(a.x(), b.x()), Math.max(a.y(), b.y()), Math.max(a.z(), b.z()));
            var bounds = failure == HostFailure.BOUNDS ? new Bounds(maximum, minimum)
                                                       : new Bounds(minimum, maximum);
            return ExecutionDriver.modelResult(available, Status.READY, bounds, 1);
        }

        public boolean supportsAdvance(double begin, double end) {
            ++advances;
            return end - begin <= .125;
        }
    }

    private static void hostJourney() {
        var callbacks = new TransferModel(HostFailure.NONE);
        var host = new Host();
        try (var model = HostMovementModel.create(new Revision(4, 2), false, 4096, callbacks);
             var context = NavigationContext.composition(setup(host), LIMITS)) {
            require(model.retainedBytes() > 0, "native model payload is reported");
            callbacks.duringPrediction = () -> refuses(Status.REENTRANT, model::close);
            try (var request = request(context, host, 42, false, Optional.empty(), model);
                 var plan = request.open(REQUEST, WORK)) {
                refuses(Status.AUTHORITY_UNRESOLVED, model::close);
                var report = ready(plan);
                long hostedPhases = 0;
                for (long i = 0; i < report.phases(); ++i) {
                    var phase = plan.phase(i).orElseThrow();
                    if (phase.extension() == HOST_PROGRAM)
                        ++hostedPhases;
                }
                require(hostedPhases == 2 && host.sawHostProgram,
                        "two hosted transfers are validated and retained");
                require(drive(plan, 42) > 0, "commands carry the hosted program token");
                require(callbacks.predictions > 0 && callbacks.samples > 0 &&
                            callbacks.enclosures > 0 && callbacks.advances > 0,
                        "native preparation and observed execution call the model");
            }
            try (var request = request(context, host, 42, true, Optional.empty(), model);
                 var session = request.openSession(REVISIONS, WORK)) {
                var report = ready(session);
                refuses(Status.AUTHORITY_UNRESOLVED, model::close);
                int hosted = 0;
                for (long index = 0; index < report.phases(); ++index)
                    if (session.phase(index).orElseThrow().extension() == HOST_PROGRAM)
                        ++hosted;
                require(hosted == 2, "repairable session retains the same hosted catalogue model");
            }
        }
    }

    private static void hostRefusals() {
        var host = new Host();
        try (var context = NavigationContext.composition(setup(host), LIMITS)) {
            for (var failure : List.of(HostFailure.THROW, HostFailure.WORK, HostFailure.BOUNDS)) {
                var callbacks = new TransferModel(failure);
                var expected =
                    failure == HostFailure.WORK ? Status.WORK_LIMIT : Status.CALLBACK_FAILURE;
                try (var model =
                         HostMovementModel.create(new Revision(4, 2), false, 4096, callbacks);
                     var request = request(context, host, 42, false, Optional.empty(), model)) {
                    Status status;
                    try (var plan = request.open(REQUEST, WORK)) {
                        var report = plan.report();
                        for (int i = 0; report.status() == Status.PLANNING && i < 10000; ++i)
                            report = plan.advance(64);
                        status = report.status();
                    } catch (PlanningException refused) {
                        status = refused.report().status();
                    }
                    require(status == expected, "host failure " + failure + " returned " + status);
                }
            }
        }
    }

    private static GravityTransfer gravityTransfer() {
        return new GravityTransfer(new Interval(0, 16), new Interval(-16, 0), new Interval(0, 16),
                                   new Interval(0, 16));
    }

    private static void gravityRefusals() {
        var valid = gravityTransfer();
        var invalid = new GravityTransfer(new Interval(Double.NaN, 16), valid.arrivalVelocity(),
                                          valid.initialChange(), valid.terminalChange());
        refuses(Status.INVALID, () -> profile(42, Optional.of(invalid)).close());
        var narrow = new GravityTransfer(new Interval(0, 1), valid.arrivalVelocity(),
                                         valid.initialChange(), valid.terminalChange());
        var host = new Host();
        try (var context = NavigationContext.composition(setup(host), LIMITS)) {
            for (var transfer : List.of(narrow, valid)) {
                host.rejectVelocityChange = true;
                try (var request = request(context, host, 42, false, Optional.of(transfer));
                     var plan = request.open(REQUEST, WORK)) {
                    var report = plan.report();
                    for (int i = 0; report.status() == Status.PLANNING && i < 10000; ++i)
                        report = plan.advance(64);
                    require(report.status() == Status.NO_PATH,
                            "physical refusal excludes the transfer");
                    require(host.sawVelocityChange == (transfer == valid),
                            "host checks follow native launch bounds");
                }
            }
        }
    }

    private static void ownership() {
        var host = new Host();
        try (var context = NavigationContext.composition(setup(host), LIMITS);
             var request = request(context, host, 42, false)) {
            host.reenter = () -> refuses(Status.REENTRANT, context::close);
            try (var plan = request.open(REQUEST, WORK)) {
                ready(plan);
            }
            var marker = new IllegalStateException("host policy failed");
            for (int i = 0; i < 2; ++i) {
                host.acquireError = i == 0 ? marker : null;
                host.sampleError = i == 1 ? marker : null;
                try (var plan = request.open(REQUEST, WORK)) {
                    throw new AssertionError("callback exception");
                } catch (PlanningException error) {
                    require(error.report().status() == Status.CALLBACK_FAILURE &&
                                error.getCause() == marker,
                            "original callback cause retained");
                }
            }
            host.sampleError = null;
            host.tooMany = true;
            long samples = host.samples;
            refuses(Status.MEMORY_LIMIT, () -> request.open(REQUEST, WORK));
            require(host.samples > samples, "oversized sample refused as a capacity error");
            host.tooMany = false;
            host.invalidPolicy = true;
            refuses(Status.CALLBACK_FAILURE, () -> request.open(REQUEST, WORK));
            host.invalidPolicy = false;
            host.acquireStatus = Status.UNSUPPORTED;
            refuses(Status.UNSUPPORTED, () -> request.open(REQUEST, WORK));
        }
        var capturedHost = new Host();
        try (var context = NavigationContext.composition(setup(capturedHost), LIMITS);
             var request = request(context, capturedHost, 42, false)) {
            context.close();
            try (var plan = request.open(REQUEST, WORK)) {
                request.close();
                ready(plan);
            }
        }
        for (var movements : List.of(List.of("unknown"), List.<String>of())) {
            var untouched = new Host();
            var original = setup(untouched);
            var ground = original.ground().orElseThrow();
            var invalid = new NavigationSourceComposition(
                Optional.of(new Ground(ground.geometry(), ground.source(), untouched,
                                       ground.samplingLimits(), movements)),
                original.volume(), original.ports(), original.transfers(), original.initialDomain(),
                original.terminalDomain(), original.limits());
            try (var context = NavigationContext.composition(invalid, LIMITS);
                 var request = request(context, untouched, 42, false)) {
                if (!movements.isEmpty()) {
                    refuses(Status.INVALID, () -> request.open(REQUEST, WORK));
                    require(untouched.acquisitions == 0 && untouched.samples == 0,
                            "unknown role rejected before sampling");
                } else
                    try (var plan = request.open(REQUEST, WORK)) {
                        var report = plan.report();
                        for (int i = 0; report.status() == Status.PLANNING && i < 10000; ++i)
                            report = plan.advance(64);
                        require(report.status() == Status.NO_PATH && untouched.acquisitions == 1,
                                "empty role never activates catalogue movements");
                    }
            }
        }
    }
    private static void resources() {
        var host = new Host();
        var setup = setup(host);
        long wire, work, peak;
        try (var context = NavigationContext.composition(setup, LIMITS)) {
            wire = context.report().wireBytes();
            work = context.report().work();
            peak = context.report().peakBytes();
        }
        var exact = new NavigationContext.Limits(16, 16, 16, peak, work, 65536, wire);
        NavigationSourceComposition.Statistics measured;
        try (var context = NavigationContext.composition(setup, exact);
             var request = request(context, host, 42, false)) {
            long credits;
            try (var plan = request.open(REQUEST, WORK)) {
                credits = ready(plan).work();
                measured = plan.sourceComposition().orElseThrow();
            }
            try (var plan = request.open(REQUEST, credits)) {
                ready(plan);
            }
            try (var plan = request.open(REQUEST, credits - 1)) {
                var report = plan.report();
                for (int i = 0; report.status() == Status.PLANNING && i < 10000; ++i)
                    report = plan.advance(64);
                require(report.status() == Status.WORK_LIMIT, "plan credit one short");
            } catch (PlanningException error) {
                require(error.report().status() == Status.WORK_LIMIT, "opening credit");
            }
        }
        require(measured.work() > 0 && measured.ports() == 6 && measured.transfers() == 3 &&
                    measured.retainedBytes() > 0 &&
                    measured.peakRetainedBytes() >= measured.retainedBytes() &&
                    measured.peakScratchBytes() > 0,
                "source preparation statistics " + measured);
        sourceBudget(measured.peakRetainedBytes(), SOURCE_LIMITS.maximumScratchBytes(),
                     Status.READY);
        sourceBudget(measured.peakRetainedBytes() - 1, SOURCE_LIMITS.maximumScratchBytes(),
                     Status.MEMORY_LIMIT);
        sourceBudget(SOURCE_LIMITS.maximumRetainedBytes(), measured.peakScratchBytes(),
                     Status.READY);
        sourceBudget(SOURCE_LIMITS.maximumRetainedBytes(), measured.peakScratchBytes() - 1,
                     Status.MEMORY_LIMIT);
        refuses(
            Status.WORK_LIMIT,
            ()
                -> NavigationContext.composition(
                    setup, new NavigationContext.Limits(16, 16, 16, peak, work - 1, 65536, wire)));
        refuses(
            Status.MEMORY_LIMIT,
            ()
                -> NavigationContext.composition(
                    setup, new NavigationContext.Limits(16, 16, 16, peak - 1, work, 65536, wire)));
        long classifications = host.classifications;
        refuses(
            Status.MEMORY_LIMIT,
            ()
                -> NavigationContext.composition(
                    setup, new NavigationContext.Limits(16, 16, 16, peak, work, 65536, wire - 1)));
        require(classifications == host.classifications, "wire refusal before native callbacks");
    }
    private static void sourceBudget(long retained, long scratch, Status expected) {
        var host = new Host();
        var original = setup(host);
        var limits = SOURCE_LIMITS;
        var bounded = new NavigationSourceComposition(
            original.ground(), original.volume(), original.ports(), original.transfers(),
            original.initialDomain(), original.terminalDomain(),
            new NavigationSourceComposition.Limits(limits.maximumPorts(), limits.maximumTransfers(),
                                                   limits.maximumMovementKeys(),
                                                   limits.maximumKeyBytes(), retained, scratch));
        try (var context = NavigationContext.composition(bounded, LIMITS);
             var request = request(context, host, 42, false)) {
            if (expected == Status.READY) {
                try (var plan = request.open(REQUEST, WORK)) {
                    ready(plan);
                }
            } else {
                refuses(expected, () -> {
                    try (var plan = request.open(REQUEST, WORK)) {
                        ready(plan);
                    }
                });
            }
        }
    }
    private static void frames() {
        var host = new Host();
        var original = setup(host);
        var frames = List.of(new PlacementRotation(0, new Vec3(0, 1, 0), 0, 0),
                             new PlacementRotation(new Rotation.Cardinal(Rotation.Axis.NEGATIVE_X,
                                                                         Rotation.Axis.POSITIVE_Y,
                                                                         Rotation.Axis.NEGATIVE_Z),
                                                   0, 0));
        for (var frame : frames) {
            for (var domain : Domain.values()) {
                var volume = original.volume().get();
                var rotated =
                    new Volume(volume.geometry(), volume.variants(), volume.source(),
                               volume.translation(), volume.movements(), Optional.of(frame));
                var only = new NavigationSourceComposition(
                    domain == Domain.GROUND ? original.ground() : Optional.empty(),
                    domain == Domain.VOLUME ? Optional.of(rotated) : Optional.empty(), List.of(),
                    List.of(), domain, domain, SOURCE_LIMITS);
                try (var context = NavigationContext.composition(only, LIMITS);
                     var request = request(context, host, 42, false)) {
                    var startState = domain == Domain.GROUND ? floor(1, 1) : air(1);
                    var goalState = domain == Domain.GROUND ? floor(5, 1) : air(13);
                    var absent = domain == Domain.GROUND ? Domain.VOLUME : Domain.GROUND;
                    request.from(absent, startState).goal(domain, goalState);
                    long acquisitions = host.acquisitions;
                    refuses(Status.UNSUPPORTED, () -> request.open(REQUEST, WORK));
                    require(acquisitions == host.acquisitions,
                            "unavailable provider refused before sampling");
                    request.from(domain, startState);
                    try (var plan = request.open(REQUEST, WORK)) {
                        ready(plan);
                        var start = plan.phase(0).orElseThrow().initial().position();
                        require(start.equals(domain == Domain.GROUND ? new Vec3(1, .5, 0)
                                                                     : new Vec3(-1, 3, -4)),
                                "explicit rotated/local endpoint");
                    }
                }
            }
        }
        taggedEndpoints(host, original);
    }
    private static void taggedEndpoints(Host host, NavigationSourceComposition setup) {
        try (var context = NavigationContext.composition(setup, LIMITS);
             var tagged = request(context, host, 42, false);
             var defaults = request(context, host, 42, false);
             var repaired = request(context, host, 42, true)) {
            var local = air(13);
            var common = new State(new Vec3(13, 3, 0), ZERO, OptionalLong.empty(), 0);
            tagged.goal(Domain.VOLUME, local);
            repaired.from(Domain.VOLUME, local).goal(Domain.GROUND, floor(15, 2));
            try (var mixed = tagged.open(REQUEST, WORK);
                 var floorPlan = defaults.open(new Revision(22, 2), WORK);
                 var session = repaired.openSession(REVISIONS, WORK)) {
                tagged.goal(Domain.GROUND, floor(15, 2));
                try (var replacement = tagged.open(new Revision(22, 4), WORK)) {
                    var replacementReport = ready(replacement);
                    require(replacement.phase(replacementReport.phases() - 1)
                                .orElseThrow()
                                .terminal()
                                .equals(floor(15, 2)),
                            "new planning capture uses the replacement tag");
                }
                var mixedReport = ready(mixed);
                var floorReport = ready(floorPlan);
                ready(session);
                require(
                    mixed.phase(mixedReport.phases() - 1).orElseThrow().terminal().equals(common) &&
                        floorPlan.phase(floorReport.phases() - 1)
                            .orElseThrow()
                            .terminal()
                            .equals(floor(15, 2)) &&
                        session.phase(0).orElseThrow().initial().equals(common),
                    "one context holds independent terminal and initial tags for plans and a session");
            }
            tagged.goal(floor(15, 2));
            try (var plan = tagged.open(new Revision(22, 3), WORK)) {
                var report = ready(plan);
                require(
                    plan.phase(report.phases() - 1).orElseThrow().terminal().equals(floor(15, 2)),
                    "untagged replacement restores the context default");
            }
        }
    }
    private static void repair() {
        var host = new Host();
        try (var context = NavigationContext.composition(setup(host), LIMITS);
             var request = request(context, host, 42, true);
             var session = request.openSession(REVISIONS, WORK)) {
            repairJourney(session, host);
        }
    }
    static void repairJourney(NavigationSession session, Host host) {
        ready(session);
        require(session.sourceComposition().orElseThrow().transfers() == 3,
                "shared session composition");
        var shortIds = new long[5];
        Arrays.fill(shortIds, -1);
        var shortCopy = session.copySourcePorts(shortIds, 4096);
        require(shortCopy.status() == Status.MEMORY_LIMIT && shortCopy.ports() == 6 &&
                    shortCopy.source().equals(REVISIONS.source()) &&
                    Arrays.stream(shortIds).allMatch(id -> id == -1),
                "no partial port copy");
        var ids = new long[6];
        Arrays.fill(ids, -1);
        long exactBytes = (long)ids.length * Long.BYTES;
        require(session.copySourcePorts(ids, exactBytes - 1).status() == Status.MEMORY_LIMIT &&
                    Arrays.stream(ids).allMatch(id -> id == -1),
                "one byte short leaves the caller array intact");
        var copied = session.copySourcePorts(ids, exactBytes);
        require(copied.status() == Status.READY && copied.source().equals(REVISIONS.source()) &&
                    Arrays.stream(ids).distinct().count() == 6,
                "native qualified IDs");
        var padded = new long[ids.length + 1];
        Arrays.fill(padded, -1);
        require(session.copySourcePorts(padded, exactBytes).equals(copied) &&
                    Arrays.equals(ids, 0, ids.length, padded, 0, ids.length) &&
                    padded[ids.length] == -1,
                "a larger destination writes only the port prefix under the exact cap");
        var grant = new Revision(45, 1);
        require(session.admit(grant, WORK).committed(), "one session authority");
        var driver = new ExecutionDriver(42, WORLD, floor(1, 1));
        var begin = session.propose(driver.current, .125).command().orElseThrow();
        var applied = driver.apply(begin, ExecutionDriver.references(session.execution(), begin));
        require(session.acknowledge(new Receipt(grant, begin.sequence(), Disposition.UNKNOWN,
                                                Issue.NONE, Status.READY, Optional.empty()))
                        .authority() == Authority.UNKNOWN,
                "unknown fence");
        // The old planning snapshot remains immutable; the new validator is a distinct host.
        var closed = new Host();
        closed.blocked = true;
        var changedWorld = new Revision(7, 2);
        var changed =
            session.repair(new Change(copied.source(), REVISIONS.graph(), new Revision(24, 2),
                                      new Revision(22, 2), changedWorld, WORK, 4096),
                           ids, closed);
        require(changed.committed(), changed.toString());
        host.blocked = true;
        require(session.publishWorld(changedWorld) == Status.READY,
                "publish observed world separately");
        var report = ready(session);
        var restored = new long[ids.length];
        require(session.copySourcePorts(restored, 4096).equals(copied) &&
                    Arrays.equals(ids, restored),
                "repair preserves the source and active port order");
        int departures = 0;
        for (long i = 0; i < report.phases(); ++i) {
            var phase = session.phase(i).orElseThrow();
            if (phase.model().identity() == 4 && phase.initial().support().isPresent()) {
                ++departures;
                require(phase.initial().position().x() == 5, "alternative declared transfer");
            }
        }
        require(departures == 1 && session.admit(new Revision(45, 2), WORK).status() ==
                                       Status.AUTHORITY_UNRESOLVED,
                "repair never replaces authority");
        require(session.propose(driver.current, .125).command().isEmpty(), "no unknown replay");
        session.acknowledge(applied);
        session.requestInterruption();
        driver.revise();
        var stop = session.propose(driver.current, .125).command().orElseThrow();
        require(stop.kind() == CommandKind.INTERRUPT, "same authority stop");
        var stopped = session.acknowledge(
            driver.apply(stop, ExecutionDriver.references(session.execution(), stop)));
        require(stopped.authority() == Authority.FREE, "observed stop frees authority");
    }
    private static void routingDomains() {
        var host = new Host();
        try (var context = NavigationContext.composition(setup(host), LIMITS);
             var air = profile(42, Optional.empty(), null,
                               builder -> builder.routing().domains(Domain.VOLUME));
             var ground = profile(42, Optional.empty(), null,
                                  builder -> builder.commonRoutingDomains(Domain.GROUND));
             var mixed =
                 profile(42, Optional.empty(), null,
                         builder -> builder.routing().domains(Domain.GROUND, Domain.VOLUME));
             var request = request(context, host, 42, false);
             var floorRequest = request(context, host, 42, true)) {
            require(air.routingDomains().equals(Set.of(Domain.VOLUME)) &&
                        ground.routingDomains().equals(Set.of(Domain.GROUND)) &&
                        mixed.routingDomains().equals(Set.of(Domain.GROUND, Domain.VOLUME)),
                    "effective policy is read from each native profile");
            request.usingProfile(air);
            long acquisitions = host.acquisitions, samples = host.samples;
            long classifications = host.classifications;
            refuses(Status.UNSUPPORTED, () -> request.open(REQUEST, WORK));
            require(host.acquisitions == acquisitions && host.samples == samples &&
                        host.classifications == classifications,
                    "excluding the endpoint domain refuses before geometry callbacks");
            request.from(Domain.VOLUME, air(3)).goal(Domain.VOLUME, air(13));
            try (var plan = request.open(REQUEST, WORK)) {
                ready(plan);
                var stats = plan.sourceComposition().orElseThrow();
                require(stats.ports() == 3 && stats.transfers() == 0 &&
                            host.acquisitions == acquisitions,
                        "Volume policy never acquires Ground");
            }
            classifications = host.classifications;
            floorRequest.usingProfile(ground).goal(floor(5, 1));
            try (var session = floorRequest.openSession(REVISIONS, WORK)) {
                ready(session);
                var ids = new long[3];
                var before = session.copySourcePorts(ids, 4096);
                require(before.status() == Status.READY && before.ports() == 3 &&
                            session.sourceComposition().orElseThrow().transfers() == 0,
                        "Ground session exposes active IDs");
                var world = new Revision(7, 2);
                var repaired = session.repair(new Change(before.source(), REVISIONS.graph(),
                                                         new Revision(24, 2), new Revision(22, 2),
                                                         world, WORK, 4096),
                                              ids, new Host());
                require(repaired.committed() && session.publishWorld(world) == Status.READY,
                        "restricted session repairs using the same active source");
                ready(session);
                var after = new long[ids.length];
                require(session.copySourcePorts(after, 4096).status() == Status.READY &&
                            Arrays.equals(ids, after) && host.classifications == classifications,
                        "repair preserves active IDs and never classifies excluded Volume");
            }
            request.usingProfile(mixed).from(floor(1, 1)).goal(floor(15, 2));
            try (var plan = request.open(new Revision(22, 3), WORK)) {
                ready(plan);
                require(plan.sourceComposition().orElseThrow().transfers() == 3,
                        "mixed policy keeps all declared transfers");
            }
        }
        refuses(Status.REFUSED,
                ()
                    -> profile(42, Optional.empty(), null,
                               builder
                               -> builder.commonRoutingDomains(Domain.GROUND)
                                      .routing()
                                      .domains(Domain.GROUND, Domain.VOLUME)));
    }
    private static SteeringProgram chainProgram() {
        try (var builder = SteeringProgram.builder(new SteeringProgram.Limits(
                 new SteeringGuard.Limits(4, 8, 4), 8192, 4, 8192, 8192, 8192, 32768));
             var seek = SteeringRecipe.builder(new SteeringRecipe.Limits(128, 8192, 4096, 2048))
                            .linear("rgn.seek")
                            .build()
                            .recipe()
                            .orElseThrow();
             var arrive = SteeringRecipe.builder(new SteeringRecipe.Limits(128, 8192, 4096, 2048))
                              .linear("rgn.arrive")
                              .build()
                              .recipe()
                              .orElseThrow()) {
            return builder
                .when(SteeringGuard.all(
                          SteeringGuard.test(new Steering.Condition(
                              Steering.SupportCondition.PRESENT, OptionalDouble.empty())),
                          SteeringGuard.test(new Steering.Condition(Steering.SupportCondition.ANY,
                                                                    OptionalDouble.of(.5)))),
                      seek)
                .otherwise(arrive)
                .build()
                .program()
                .orElseThrow();
        }
    }

    private static NavigationProfile chainProfile() {
        try (var program = chainProgram()) {
            return profile(
                42, Optional.empty(), null,
                builder
                -> builder
                       .requestPolicy(
                           NavigationSections.Policy.allow(NavigationSections.Section.FOLLOWING))
                       .routing()
                       .domains(Domain.GROUND, Domain.VOLUME)
                       .end()
                       .smoothing(new PlanSmoothing.Parameters(
                           new PlanSmoothing.Limits(2, 1024, 64, 16, 4, 16, 1 << 20, 1 << 20),
                           Optional.empty(), Optional.empty()))
                       .then(PlanSmoothing.Strategy.GREEDY_SHORTCUT)
                       .then(PlanSmoothing.Strategy.CATMULL_ROM)
                       .end()
                       .steering(new NavigationSections.SteeringSettings(
                           ProfileSteeringContract.steeringSettings(false), 4, 65536,
                           new Steering.CompositionSettings(OptionalDouble.empty(),
                                                            OptionalDouble.empty()),
                           Optional.empty()))
                       .program(program)
                       .end()
                       .following(new ProfileFollowing.Parameters(
                           1, 64, new ProfileFollowing.Limits(2, 4, 8, 3, 128, 65536, 65536),
                           Optional.empty()))
                       .useSteeringProgram()
                       .weights(List.of(1., .5, 0.))
                       .guideRecovery(4)
                       .end()
                       .execution(new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .125, 65536))
                       .recovery(new NavigationRecovery(
                           Optional.of(new NavigationRecovery.DeviationLimits(.01, .01)),
                           NavigationRecovery.Continuation.REPLAN,
                           NavigationRecovery.Continuation.WAIT_FOR_OBSERVATION, false))
                       .end());
        }
    }

    private static void verifyChainProgram(NavigationProfile profile) {
        var limits = new SteeringPhase.ProfileLimits(65536, 64, 64, 65536, 32768);
        var template = SteeringRecipePhaseContract.request(true, limits);
        for (int branch = 0; branch < 2; ++branch) {
            var velocity = new Vec3(branch * .75, 0, 0);
            var state = new State(floor(1, 1).position(), velocity, OptionalLong.of(1), 0);
            var world = template.world();
            var observed = new Observation(42, world.source(), 1, 0, state, Optional.empty());
            int expected = branch;
            var source = new SteeringPhase.Acquired(selected -> {
                require(selected.branch() == expected &&
                            selected.recipe().linear().orElseThrow().equals(
                                expected == 0 ? "rgn.seek" : "rgn.arrive"),
                        "retained profile selects the native branch");
                require(selected.consume(2), "bounded host acquisition");
                return SteeringProgram.Observation.ready(template.composition());
            });
            var input =
                new SteeringPhase.ProfileRequest(world, template.execution(), observed, "surface",
                                                 template.duration(), limits, source, null, null);
            var host = new ProfileSteeringContract.Host();
            try (var phase = profile.prepareSteeringPhase(input, host).phase().orElseThrow()) {
                require(host.resolves == 1 && host.validations == 1,
                        "selected local phase reaches the host before route admission");
            }
        }
    }

    private static Revision repairChain(NavigationSession session, Host live) {
        var ids = new long[6];
        var copied = session.copySourcePorts(ids, 4096);
        require(copied.status() == Status.READY && copied.ports() == ids.length,
                "repair uses the declared port IDs");
        var closed = new Host();
        closed.blocked = true;
        var changedWorld = new Revision(7, 2);
        var changed =
            session.repair(new Change(copied.source(), REVISIONS.graph(), new Revision(24, 2),
                                      new Revision(22, 2), changedWorld, WORK, 4096),
                           ids, closed);
        require(changed.committed(), changed.toString());
        live.blocked = true;
        require(session.publishWorld(changedWorld) == Status.READY, "live revision publication");
        var report = ready(session);
        for (long i = 0; i < report.phases(); ++i) {
            var phase = session.phase(i).orElseThrow();
            if (phase.model().identity() == 4 && phase.initial().support().isPresent()) {
                require(phase.initial().position().x() == 5, "repair takes the alternate transfer");
                return changedWorld;
            }
        }
        throw new AssertionError("repaired route has no departure transfer");
    }

    private record GuidePermissions(List<Long> air, List<Long> fixed) {}

    private static GuidePermissions guidePermissions(NavigationSession session,
                                                     PathFollowing.Guide guide) {
        var air = new ArrayList<Long>();
        var fixed = new ArrayList<Long>();
        long previous = 0;
        for (long i = 0; i < guide.phaseCount(); ++i) {
            long model = session.phase(i).orElseThrow().model().identity();
            if (model == 5 && air.isEmpty())
                air.add(i);
            if (i != 0 && (model == 4 || previous == 4))
                fixed.add(i);
            previous = model;
        }
        require(air.size() == 1 && fixed.size() >= 2,
                "editable Volume and fixed transfer junctions");
        return new GuidePermissions(air, fixed);
    }

    private static PathFollowing.Request followRequest(PathFollowing.Guide guide,
                                                       GuidePermissions permissions, long revision,
                                                       Revision authority) {
        return new PathFollowing.Request(
            new PathFollowing.Permissions(guide, new Revision(82, revision), permissions.air(),
                                          permissions.fixed()),
            new Revision(83, 1), authority, 65536, 4096, WORK);
    }

    private static void followChain(NavigationSession session, Revision authority) {
        var original = session.followingGuide().orElseThrow();
        var permissions = guidePermissions(session, original);
        var output =
            new Revision(original.revision().identity(), original.revision().revision() + 1);
        var permission = new Revision(79, 1);
        var denied = session.smooth(original.episode(),
                                    new PlanSmoothing.Input(original.revision(), permission, output,
                                                            permissions.air(), permissions.fixed(),
                                                            true, 0, 4096));
        require(!denied.committed() && session.followingGuide().orElseThrow().equals(original),
                "no publication on smoothing work refusal");
        var smoothed = session.smooth(
            original.episode(),
            new PlanSmoothing.Input(original.revision(), permission, output, permissions.air(),
                                    permissions.fixed(), true, WORK, 4096));
        require(smoothed.committed() && smoothed.completedPasses() == 2, smoothed.toString());
        var stale = session.follow(followRequest(original, permissions, 1, authority));
        require(!stale.committed() && stale.status() == Status.STALE, stale.toString());
        var current = session.followingGuide().orElseThrow();
        var admitted = session.follow(
            followRequest(current, guidePermissions(session, current), 2, authority));
        require(current.revision().equals(output) && admitted.committed(), admitted.toString());
    }

    private static void driveChain(NavigationSession session, Revision world, Revision authority,
                                   boolean disturb) {
        var driver = new ExecutionDriver(42, world, floor(1, 1));
        var execution = session.execution();
        for (int tick = 0; tick < 256; ++tick) {
            var proposal = session.propose(driver.current, .125);
            var command =
                proposal.command().orElseThrow(() -> new AssertionError(proposal.report()));
            require(command.execution().equals(authority), "one owner throughout the route");
            var report = session.acknowledge(
                driver.apply(command, ExecutionDriver.references(execution, command),
                             SourceCompositionContract::observeContact));
            if (disturb && command.kind() == CommandKind.ADVANCE && !command.phaseFinal() &&
                !driver.current.state().velocity().equals(ZERO)) {
                var before = driver.current;
                var state = before.state();
                var v = state.velocity();
                var changed = new State(state.position(), new Vec3(v.x(), v.y(), v.z() + .05),
                                        state.support(), state.hostState());
                driver.current =
                    new Observation(before.body(), before.source(), before.version() + 1,
                                    before.time(), changed, before.owner());
                var recovery = session.propose(driver.current, .125);
                var decision = recovery.report().recovery().orElseThrow();
                require(recovery.command().isEmpty() &&
                            decision.action() == NavigationRecovery.Action.STOP_THEN_REPLAN &&
                            !decision.stopObserved(),
                        "configured recovery needs a stop receipt");
                var stop = session.propose(driver.current, .125).command().orElseThrow();
                require(stop.kind() == CommandKind.INTERRUPT && stop.execution().equals(authority),
                        "same authority commands braking");
                var stopped = session.acknowledge(driver.apply(stop, null));
                require(stopped.phase() == MovementExecution.Phase.INTERRUPTED &&
                            stopped.authority() == Authority.FREE &&
                            stopped.recovery().orElseThrow().stopObserved() &&
                            stopped.arrival().isEmpty(),
                        "only a physical stop settles recovery");
                return;
            }
            if (report.phase() == MovementExecution.Phase.COMPLETED) {
                var arrival = report.arrival().orElseThrow();
                require(!disturb && arrival.state().equals(floor(15, 2)) &&
                            arrival.owner().isEmpty(),
                        "followed mixed route arrives by observed receipts");
                return;
            }
        }
        throw new AssertionError("route did not reach its observed terminal state");
    }

    private static void chain() {
        try (var profile = chainProfile()) {
            verifyChainProgram(profile);
            var following = new NavigationSections.Following(
                Optional.empty(), List.of(1., 0.), 1, 64, 2, 4, 8, 2, 128, 65536, 65536, 4,
                Optional.empty(), Optional.empty(), true);
            try (var request = profile.forRequest(
                     new NavigationRequest(new Revision(205, 1), Optional.of(new Revision(206, 1)),
                                           Optional.empty(), OptionalLong.empty()),
                     NavigationSections.builder().following(following).build(),
                     SectionRequestContract.LIMITS)) {
                var report = request.sectionRequestReport().orElseThrow();
                require(
                    report.configuration().orElseThrow().following().orElseThrow().equals(
                        following) &&
                        report.repair().orElseThrow().following().orElseThrow().equals(following),
                    "native inspection preserves conditional following in both snapshots");
            }
            for (boolean disturb : List.of(false, true)) {
                var host = new Host();
                try (var context = NavigationContext.composition(setup(host), LIMITS);
                     var request = context.agent(42, new AgentPlanRequest.Limits(4096))
                                       .usingProfile(profile)
                                       .in(new World(WORLD, new Vec3(0, -10, 0), host))
                                       .planning(new World(WORLD, new Vec3(0, -10, 0), new Host()))
                                       .from(Domain.GROUND, floor(1, 1))
                                       .goal(Domain.GROUND, floor(15, 2));
                     var session = request.openSession(REVISIONS, WORK)) {
                    ready(session);
                    var world = disturb ? WORLD : repairChain(session, host);
                    var authority = new Revision(81, 1);
                    require(!session.admit(authority, WORK).committed(),
                            "raw admission cannot bypass the selected program");
                    followChain(session, authority);
                    driveChain(session, world, authority, disturb);
                }
            }
        }
    }

    private static void requireNoGeometryCalls(Host host) {
        require(host.acquisitions == 0 && host.samples == 0 && host.classifications == 0,
                "Selection leaves geometry and sampling untouched");
    }

    private static void selection() {
        var host = new Host();
        var input = setup(host);
        try (var profile = profile(42, Optional.empty())) {
            for (var mode : SelectionMode.values()) {
                var check = input.checkSelection(profile, mode, SELECTION);
                require(check.status() == Status.READY && check.work() > 0,
                        "Ground, Volume and transfers selected in " + mode + ": " + check);
                require(input.checkSelection(profile, mode, SELECTION).equals(check),
                        "Independent preflight has deterministic work");
            }
        }
        requireNoGeometryCalls(host);
    }

    private static void selectionRefusals() {
        var host = new Host();
        var input = setup(host);
        try (var staticOnly = profile(42, Optional.empty(), null, builder -> {}, null, false);
             var wrongDomain = profile(42, Optional.empty(), null,
                                       builder -> builder.routing().domains(Domain.VOLUME))) {
            require(input.checkSelection(staticOnly, SelectionMode.STATIC, SELECTION).status() ==
                        Status.READY,
                    "A static profile accepts a static selection");
            var noRepair = input.checkSelection(staticOnly, SelectionMode.REPAIR, SELECTION);
            require(noRepair.status() == Status.UNSUPPORTED && noRepair.work() == 0,
                    "Missing repair has precedence before descriptor conversion");
            require(input.checkSelection(wrongDomain, SelectionMode.STATIC, SELECTION).status() ==
                        Status.UNSUPPORTED,
                    "Endpoints require a permitted domain");
            var ground = input.ground().orElseThrow();
            var duplicate = new Ground(ground.geometry(), ground.source(), ground.sampling(),
                                       ground.samplingLimits(), List.of("surface", "surface"));
            var ambiguous = new NavigationSourceComposition(
                Optional.of(duplicate), input.volume(), input.ports(), input.transfers(),
                input.initialDomain(), input.terminalDomain(), input.limits());
            require(
                ambiguous.checkSelection(staticOnly, SelectionMode.STATIC, SELECTION).status() ==
                    Status.INVALID,
                "A role rejects duplicate movement generations");
            input.transfers().set(0, new Transfer(0, 1, "transfer", 3));
            require(input.checkSelection(staticOnly, SelectionMode.STATIC, SELECTION).status() ==
                        Status.INVALID,
                    "Transfer must use a duration declared by its model");
            input.transfers().set(0, new Transfer(0, 1, "missing", 2));
            require(input.checkSelection(staticOnly, SelectionMode.STATIC, SELECTION).status() ==
                        Status.INVALID,
                    "Transfer requires a selected movement");
        }
        requireNoGeometryCalls(host);
    }

    private static void selectionResources() {
        var host = new Host();
        var input = setup(host);
        try (var profile = profile(42, Optional.empty())) {
            var complete = input.checkSelection(profile, SelectionMode.STATIC, SELECTION);
            require(complete.status() == Status.READY, "Measure the successful check");
            var exact = new SelectionBudget(complete.work(), SELECTION.inputBytes());
            require(input.checkSelection(profile, SelectionMode.STATIC, exact).equals(complete),
                    "Exact work grant succeeds");
            var lessWork = new SelectionBudget(exact.work() - 1, exact.inputBytes());
            var limited = input.checkSelection(profile, SelectionMode.STATIC, lessWork);
            require(limited.status() == Status.WORK_LIMIT && limited.work() > 0 &&
                        limited.work() <= lessWork.work(),
                    "One short credit reports consumed work within its grant");
            var emptyWork = input.checkSelection(profile, SelectionMode.STATIC,
                                                 new SelectionBudget(0, exact.inputBytes()));
            require(emptyWork.status() == Status.WORK_LIMIT && emptyWork.work() == 0,
                    "Zero credits refuse before conversion");
            require(input.checkSelection(profile, SelectionMode.STATIC,
                                         new SelectionBudget(exact.work(), 0))
                            .status() == Status.MEMORY_LIMIT,
                    "Conversion quota is independent of work");
            var cap = input.limits();
            var noScratch = new NavigationSourceComposition(
                input.ground(), input.volume(), input.ports(), input.transfers(),
                input.initialDomain(), input.terminalDomain(),
                new NavigationSourceComposition.Limits(
                    cap.maximumPorts(), cap.maximumTransfers(), cap.maximumMovementKeys(),
                    cap.maximumKeyBytes(), cap.maximumRetainedBytes(), 0));
            require(noScratch.checkSelection(profile, SelectionMode.STATIC, exact).status() ==
                        Status.MEMORY_LIMIT,
                    "Selector scratch is independent of staging bytes");
        }
        requireNoGeometryCalls(host);
    }

    private static void selectionOwnership() throws Exception {
        var host = new Host();
        var input = setup(host);
        var profile = profile(42, Optional.empty());
        NavigationSourceComposition.SelectionCheck report;
        try (profile) {
            var otherThread = new FutureTask<>(() -> {
                try {
                    input.checkSelection(profile, SelectionMode.STATIC, SELECTION);
                    throw new AssertionError("Expected confinement of the native profile");
                } catch (PlanningException refusal) {
                    return refusal.report();
                }
            });
            Thread.ofVirtual().start(otherThread);
            var refused = otherThread.get();
            require(refused.status() == Status.WRONG_THREAD && refused.work() == 0,
                    "Wrong thread is rejected before borrowing the profile");
            report = input.checkSelection(profile, SelectionMode.STATIC, SELECTION);
        }
        require(report.status() == Status.READY && report.work() > 0,
                "A selection report remains readable after its profile closes");
        try {
            input.checkSelection(profile, SelectionMode.STATIC, SELECTION);
            throw new AssertionError("Expected refusal of a closed profile");
        } catch (IllegalStateException expected) {
            requireNoGeometryCalls(host);
        }
    }

    private static AgentPlanRequest rankingRequest(NavigationContext context, Host host,
                                                   AgentPlanRequest.Limits limits) {
        var request = context.agent(42, limits);
        try (var profile = profile(42, Optional.empty())) {
            return request.usingProfile(profile)
                .in(new World(WORLD, new Vec3(0, -10, 0), host))
                .from(Domain.GROUND, floor(1, 1));
        }
    }

    private static void rankedJourney() {
        var host = new Host();
        var candidates = new LinkedList<>(
            List.of(new DestinationRanking.Candidate(83, Domain.GROUND, floor(15, 2), true, 100),
                    new DestinationRanking.Candidate(17, Domain.VOLUME, air(13), true, 0),
                    new DestinationRanking.Candidate(10, Domain.VOLUME, air(20), true, 0),
                    new DestinationRanking.Candidate(3, Domain.GROUND, floor(3, 1), false, 0),
                    new DestinationRanking.Candidate(-1, Domain.GROUND, floor(1, 1), true, 300)));
        try (var context = NavigationContext.composition(setup(host), LIMITS);
             var request = rankingRequest(context, host, new AgentPlanRequest.Limits(4096));
             var ranking = request.rank(REQUEST, candidates, WORK)) {
            candidates.clear();
            var entries = ranking.entries();
            require(entries.size() == 5 && entries.get(0).id() == 17 && entries.get(1).id() == 83 &&
                        entries.get(2).id() == -1 &&
                        entries.get(2).costs().orElseThrow().route() == 0 &&
                        entries.get(3).eligibility() == Eligibility.EXCLUDED &&
                        entries.get(4).eligibility() == Eligibility.ABSENT &&
                        entries.get(3).costs().isEmpty() && entries.get(4).costs().isEmpty(),
                    "the native order, exact origin, excluded and absent values are preserved");
            require(ranking.report().graph().equals(REQUEST) &&
                        ranking.report().world().equals(WORLD) &&
                        ranking.report().traversal().expansions() > 0,
                    "the snapshot reports the native revisions and traversal");
            try {
                entries.clear();
                throw new AssertionError("ranking entries can be mutated");
            } catch (UnsupportedOperationException expected) {
                require(entries.size() == 5, "immutable published entries");
            }
            refuses(Status.INVALID, () -> ranking.open(10, new Revision(22, 2)));
            try (var selected = ranking.open(17, new Revision(22, 3))) {
                var report = ready(selected);
                require(
                    selected.phase(report.phases() - 1)
                            .orElseThrow()
                            .terminal()
                            .position()
                            .equals(new Vec3(13, 3, 0)) &&
                        report.cost() == entries.getFirst().costs().orElseThrow().route() &&
                        host.acquisitions == 1,
                    "selected Volume endpoint keeps its ranked cost, frame and generated source");
            }
            refuses(Status.INVALID, () -> ranking.open(83, new Revision(22, 4)));
        }
    }

    private static void rankedOwnership() throws Exception {
        var host = new Host();
        var replacement = new Host();
        var targets =
            List.of(new DestinationRanking.Candidate(91, Domain.GROUND, floor(15, 2), true, 0));
        DestinationRanking ranking;
        try (var context = NavigationContext.composition(setup(host), LIMITS);
             var request = rankingRequest(context, host, new AgentPlanRequest.Limits(4096))) {
            ranking = request.rank(REQUEST, targets, WORK);
            request.in(new World(new Revision(7, 2), new Vec3(0, -10, 0), replacement))
                .goal(floor(3, 1));
        }
        try (ranking) {
            var thread = new FutureTask<>(() -> {
                refuses(Status.WRONG_THREAD, () -> ranking.open(91, new Revision(22, 2)));
                return ranking.entries().getFirst().id();
            });
            Thread.startVirtualThread(thread);
            require(thread.get() == 91, "facts are transferable, selection is owner-thread");
            try (var plan = ranking.open(91, new Revision(22, 3))) {
                require(plan.report().work() > ranking.report().work(),
                        "selection increases the existing grant instead of restarting it");
                ranking.close();
                require(ranking.entries().size() == 1 && ranking.report().world().equals(WORLD),
                        "copied facts survive ranking closure");
                ready(plan);
                drive(plan, 42);
            }
            require(host.acquisitions == 1 && replacement.acquisitions == 0,
                    "plan survives both handles and uses the original world");
        }
    }

    private static void rankedResources() {
        var host = new Host();
        var controls = NativeAgentRequest.controls();
        var targets = List.of(new DestinationRanking.Candidate(5, Domain.VOLUME, air(13), true, 0));
        long wire = controls.revisionBytes() + controls.destinationBytes();
        try (var context = NavigationContext.composition(setup(host), LIMITS);
             var shortWire = rankingRequest(context, host, new AgentPlanRequest.Limits(wire - 1));
             var shortMemory =
                 rankingRequest(context, host, new AgentPlanRequest.Limits(wire, 0, 0));
             var request = rankingRequest(context, host, new AgentPlanRequest.Limits(wire))) {
            refuses(Status.MEMORY_LIMIT, () -> shortWire.rank(REQUEST, targets, WORK));
            refuses(Status.MEMORY_LIMIT, () -> shortMemory.rank(REQUEST, targets, WORK));
            refuses(Status.WORK_LIMIT, () -> request.rank(REQUEST, targets, 0));
            require(host.acquisitions == 0,
                    "conversion quotas checked before any host acquisition");
            long work;
            long peak;
            try (var ranked = request.rank(REQUEST, targets, WORK)) {
                work = ranked.report().work();
                peak = ranked.report().peakBytes();
                require(peak >= ranked.report().residentBytes() && work > 2,
                        "measured aggregate PMR and work include decoding and publication");
            }
            try (var exact = request.rank(REQUEST, targets, work)) {
                require(exact.report().work() == work && exact.entries().size() == 1,
                        "the measured grant publishes the full result");
                refuses(Status.WORK_LIMIT, () -> exact.open(5, new Revision(22, 2)));
            }
            try {
                request.rank(REQUEST, targets, work - 1).close();
                throw new AssertionError("the output budget was silently renewed");
            } catch (PlanningException expected) {
                require(expected.report().status() == Status.WORK_LIMIT &&
                            expected.report().work() == work - 1,
                        "an exhausted publication releases the staged ranking");
            }
            try (var capped = rankingRequest(context, host,
                                             new AgentPlanRequest.Limits(wire, peak - 1, 0))) {
                refuses(Status.MEMORY_LIMIT, () -> capped.rank(REQUEST, targets, WORK));
            }
            var many = new ArrayList<DestinationRanking.Candidate>();
            for (int index = 0; index < 1024; ++index)
                many.add(
                    new DestinationRanking.Candidate(index, Domain.GROUND, floor(3, 1), false, 0));
            try (var large = rankingRequest(
                     context, host,
                     new AgentPlanRequest.Limits(controls.revisionBytes() +
                                                 controls.destinationBytes() * many.size()));
                 var ranked = large.rank(REQUEST, many, WORK)) {
                require(
                    ranked.entries().size() == many.size() &&
                        ranked.entries().getLast().id() == 1023 &&
                        ranked.report().residentBytes() == 0,
                    "bulk publication bounds local references and releases an unselectable owner");
            }
        }
    }

    private static void rankedCallbacks() {
        var host = new Host();
        var targets =
            List.of(new DestinationRanking.Candidate(7, Domain.GROUND, floor(15, 2), true, 0));
        try (var context = NavigationContext.composition(setup(host), LIMITS);
             var request = rankingRequest(context, host, new AgentPlanRequest.Limits(4096))) {
            var witness = new IllegalArgumentException("destination sampling");
            host.sampleError = witness;
            try {
                request.rank(REQUEST, targets, WORK).close();
                throw new AssertionError("lost sampling failure");
            } catch (PlanningException error) {
                require(error.report().status() == Status.CALLBACK_FAILURE &&
                            error.getCause() == witness,
                        "the original host cause is preserved by the ranking result");
            }
            host.sampleError = null;
            host.reenter = () -> request.rank(REQUEST, targets, WORK).close();
            try {
                request.rank(REQUEST, targets, WORK).close();
                throw new AssertionError("reentrant ranking published an owner");
            } catch (PlanningException error) {
                require(error.report().status() == Status.CALLBACK_FAILURE &&
                            error.getCause() instanceof PlanningException reentrant &&
                            reentrant.report().status() == Status.REENTRANT,
                        "callbacks cannot open another ranking");
            }
            try (var recovered = request.rank(REQUEST, targets, WORK)) {
                require(recovered.entries().getFirst().eligibility() == Eligibility.REACHABLE,
                        "an explicit fresh call remains possible after refused callbacks");
            }
        }
    }

    public static void main(String[] args) throws Exception {
        require(args.length == 2 || args.length == 3, "library/[package JAR/]category");
        NavigationContext.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "journeys" -> journeys(Optional.empty());
        case "gravity" -> journeys(Optional.of(gravityTransfer()));
        case "gravityRefusals" -> gravityRefusals();
        case "hostJourney" -> hostJourney();
        case "hostRefusals" -> hostRefusals();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "frames" -> frames();
        case "domains" -> routingDomains();
        case "rankedJourney" -> rankedJourney();
        case "rankedOwnership" -> rankedOwnership();
        case "rankedResources" -> rankedResources();
        case "rankedCallbacks" -> rankedCallbacks();
        case "repair" -> repair();
        case "chain" -> chain();
        case "selection" -> selection();
        case "selectionRefusals" -> selectionRefusals();
        case "selectionResources" -> selectionResources();
        case "selectionOwnership" -> selectionOwnership();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS source composition " + category);
    }
}
