// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.dsl.MixedNavigation;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.Policy;
import rgn.motion.following.OrientedFollowing.PoseSample;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundHost.Sample;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.mixed.MixedPlanner;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.navigation.mixed.MixedRequest.Port;
import rgn.navigation.mixed.MixedRequest.ProfilePort;
import rgn.navigation.mixed.MixedRequest.Volume;
import rgn.navigation.mixed.MixedRequest.VolumeGeometry;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.profile.NavigationProfile.NamedMove;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ExecutionDriver.expectRetained;
import static rgn.ExecutionDriver.references;

public final class MixedContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision EXECUTION = new Revision(10, 1);
    private static final double STEP = .125;
    private static final double ERROR = 1e-6;
    private static final List<Long> MODELS = List.of(3L, 4L, 5L, 6L, 3L);
    private static final PlacementRotation CARDINAL = new PlacementRotation(
        new Rotation.Cardinal(Rotation.Axis.NEGATIVE_Z, Rotation.Axis.POSITIVE_Y,
                              Rotation.Axis.POSITIVE_X),
        0, 0);
    private static final PlacementRotation NONCARDINAL =
        new PlacementRotation(2, new Vec3(0, 1, 0), 1e-10, 1e-12);

    private enum FrameCase { TRANSLATED, CARDINAL, NONCARDINAL }

    private MixedContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 3) {
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
            var planner = MixedPlanner.load(Path.of(args[0]));
            switch (args[2]) {
            case "profile" -> {
                profileFailures();
                profileRepairs();
            }
            case "oriented" -> orientedJourneys();
            case "integrated-smoothing" -> {
                for (var mode : FrameCase.values()) {
                    journey(planner, false, mode, true);
                    journey(planner, false, mode, true, true);
                }
            }
            default -> throw new IllegalArgumentException(args[2]);
            }
            return;
        }
        var planner = MixedPlanner.load(Path.of(args[0]));
        journey(planner, false, FrameCase.TRANSLATED);
        journey(planner, true, FrameCase.TRANSLATED);
        journey(planner, false, FrameCase.CARDINAL);
        journey(planner, false, FrameCase.NONCARDINAL);
        journey(planner, true, FrameCase.NONCARDINAL);
        for (var mode : FrameCase.values()) {
            journey(planner, false, mode, true);
            journey(planner, false, mode, false, true);
            journey(planner, false, mode, true, true);
        }
        profileFailures();
        profileRepairs();
        orientedJourneys();
        frameFailures(planner);
        failures(planner);
        System.out.println(
            "mixed Java: arrival, airborne receipt reconciliation, callbacks, ports, quotas");
    }

    private static void profileRepairs() {
        revisable(FrameCase.TRANSLATED, IncrementalStrategy.D_STAR_LITE);
        revisable(FrameCase.NONCARDINAL, IncrementalStrategy.LPA_STAR);
        revisable(FrameCase.CARDINAL, IncrementalStrategy.D_STAR);
    }

    private static void orientedJourneys() {
        for (var mode : FrameCase.values()) {
            oriented(mode);
        }
    }

    private static MixedRequest fixture(long bytes, long work, long choices) {
        var a = new Vec3(0, 0, -3);
        var b = new Vec3(0, 0, 3);
        var c = new Vec3(4, 0, 3);
        var d = new Vec3(4, 0, -3);
        var e = new Vec3(12, 0, -3);
        var f = new Vec3(12, 0, 3);
        var g = new Vec3(16, 0, 3);
        var h = new Vec3(16, 0, -3);
        var mesh =
            new Mesh(List.of(new Triangle(a, b, c), new Triangle(a, c, d), new Triangle(e, f, g),
                             new Triangle(e, g, h)),
                     ZERO, Up.POSITIVE_Y, new Bounds(new Vec3(-1, -1, -4), new Vec3(17, 4, 4)), .25,
                     .125, 1, .125, .25, 1e-5, 45, 1.3F, 12, 0, 0, 6);
        var limits = new GroundRequest.Limits(work, bytes, 1 << 24, 1 << 22, 1 << 20, 1024, 1 << 22,
                                              1024, 2048, 1 << 22, 1 << 20, 1 << 18, 16, 1 << 20,
                                              1 << 20, 1 << 18, choices);
        var ground = new GroundRequest(
            new Revision(1, 1), new Revision(2, 1), 42, mesh, new Vec3(0, -10, 0), ground(1),
            ground(15), List.of(move(3, Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED, 4)),
            new Settings(SearchStrategy.A_STAR, 1, 1, ERROR, ERROR, ERROR, STEP), limits);
        var air =
            new Volume(new Domain(new Vec3(3, 2, -2), new Bounds(ZERO, new Vec3(10, 4, 4)), 3),
                       List.of(new Variant(ZERO, 0)),
                       List.of(new VolumeRequest.Move(
                           move(5, Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN, 10), 40)),
                       1 << 20, 1 << 20, 1024, 1 << 20, 1 << 20, 64);
        return new MixedRequest(
            ground, air,
            new Port(ground(3), localAir(1),
                     move(4, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY, 5)),
            new Port(ground(13), localAir(9),
                     move(6, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY, 5)));
    }

    private static CubicMovement move(long id, Contact contact, EndpointSupport endpoints,
                                      double range) {
        return new CubicMovement(new Revision(id, 1), 20, 40, range, 2, range, 2, 1, 0, 0,
                                 MovementMetric.SPATIAL, contact, endpoints);
    }

    private static State ground(double x) {
        return observeContact(new State(new Vec3(x, .5, 0), ZERO, OptionalLong.empty(), 0));
    }

    private static State localAir(double x) {
        return new State(new Vec3(x, 1, 2), ZERO, OptionalLong.empty(), 0);
    }

    private static State observeContact(State state) {
        var point = state.position();
        var support = Math.abs(point.y() - .5) < ERROR ? OptionalLong.of(point.x() < 8 ? 1 : 2)
                                                       : OptionalLong.empty();
        return new State(point, state.velocity(), support, state.hostState());
    }

    private static MixedRequest orient(MixedRequest request, FrameCase mode) {
        return switch (mode) {
            case TRANSLATED -> request;
            case CARDINAL ->
                withFrame(request, new Vec3(3, 2, -2),
                          new Bounds(new Vec3(-4, 0, 0), new Vec3(6, 4, 10)), new Vec3(-2, 1, 1),
                          new Vec3(-2, 1, 9), new Vec3(0, 1, 1), new Vec3(0, -1, 1));
            case NONCARDINAL ->
                withFrame(request, new Vec3(4, 2, 0),
                          new Bounds(new Vec3(-4, 0, -4), new Vec3(10, 4, 10)), new Vec3(0, 1, 0),
                          new Vec3(24.0 / 5, 1, 32.0 / 5), new Vec3(1, 1, 0), new Vec3(1, -1, 0));
        };
    }

    private static MixedRequest withFrame(MixedRequest request, Vec3 origin, Bounds bounds,
                                          Vec3 start, Vec3 end, Vec3 startVelocity,
                                          Vec3 endVelocity) {
        var air = request.volume();
        var volume =
            new Volume(new Domain(origin, bounds, air.domain().maximumDepth()), air.variants(),
                       air.moves(), air.temporaryBytes(), air.retainedBytes(), air.cells(),
                       air.sourceBytes(), air.sourceScratchBytes(), air.proposalsPerState());
        return new MixedRequest(request.ground(), volume,
                                new Port(request.departure().ground(),
                                         new State(start, startVelocity, OptionalLong.empty(), 0),
                                         request.departure().transfer()),
                                new Port(request.arrival().ground(),
                                         new State(end, endVelocity, OptionalLong.empty(), 0),
                                         request.arrival().transfer()));
    }

    private static boolean near(Vec3 a, Vec3 b) {
        return Math.abs(a.x() - b.x()) < ERROR && Math.abs(a.y() - b.y()) < ERROR &&
            Math.abs(a.z() - b.z()) < ERROR;
    }

    private static void journey(MixedPlanner planner, boolean stop, FrameCase mode) {
        journey(planner, stop, mode, false);
    }

    static void cardinalPlacements(MixedPlanner planner) {
        journey(planner, false, FrameCase.CARDINAL);
        journey(planner, false, FrameCase.CARDINAL, true, true);
        var request = orient(fixture(4096, 4_000_000, 4), FrameCase.CARDINAL);
        rejectFrame(planner, request,
                    new PlacementRotation(new Rotation.Cardinal(Rotation.Axis.POSITIVE_X,
                                                                Rotation.Axis.POSITIVE_Y,
                                                                Rotation.Axis.NEGATIVE_Z),
                                          0, 0),
                    Status.INVALID);
        rejectFrame(planner, request,
                    new PlacementRotation(new Rotation.Cardinal(Rotation.Axis.POSITIVE_X,
                                                                Rotation.Axis.POSITIVE_X,
                                                                Rotation.Axis.POSITIVE_Z),
                                          0, 0),
                    Status.INVALID);
        rejectFrame(planner, request, new PlacementRotation(CARDINAL.rotation(), -1, 0),
                    Status.INVALID);
        rejectFrame(planner, request, new PlacementRotation(CARDINAL.rotation(), 0, Double.NaN),
                    Status.INVALID);
    }

    private static MixedRequest smoothingFixture(MixedRequest request) {
        var air = request.volume();
        var original = air.moves().getFirst();
        var move = original.movement();
        // The two generated legs may merge into one four-second phase.
        var model = new Revision(move.model().identity(), move.model().revision() + 1);
        var boundedLeg =
            new CubicMovement(model, move.speed(), move.acceleration(), move.range(), 4, 6,
                              move.duration(), move.costPerSecond(), move.fixedCost(),
                              move.priority(), move.metric(), move.contact(), move.endpoints());
        var volume = new Volume(
            air.domain(), air.variants(),
            List.of(new VolumeRequest.Move(boundedLeg, original.maximumControlAcceleration())),
            air.temporaryBytes(), air.retainedBytes(), air.cells(), air.sourceBytes(),
            air.sourceScratchBytes(), air.proposalsPerState());
        return new MixedRequest(request.ground(), volume, request.departure(), request.arrival());
    }

    private static PlanSmoothing.Settings smoothingSettings() {
        return new PlanSmoothing.Settings(
            List.of(PlanSmoothing.Strategy.GREEDY_SHORTCUT, PlanSmoothing.Strategy.CATMULL_ROM),
            new PlanSmoothing.Limits(2, 1024, 32, 8, 1, 4, 1 << 18, 1 << 18), Optional.empty());
    }

    private static NavigationPlan openSmoothed(MixedPlanner planner, MixedRequest request,
                                               Host world, FrameCase mode) {
        var settings = smoothingSettings();
        return switch (mode) {
            case TRANSLATED -> planner.openWithSmoothing(request, world, world::classify, settings);
            case CARDINAL ->
                planner.openWithSmoothing(request, world, world::classify, CARDINAL, settings);
            case NONCARDINAL ->
                planner.openWithSmoothing(request, world, world::classify, NONCARDINAL, settings);
        };
    }

    private static void smoothMixed(NavigationPlan plan, Host world, Report planning,
                                    Revision volumeModel) {
        require(planning.phases() == 6 && planning.duration() == 12,
                "two eligible air legs before smoothing");
        var takeoff = plan.phase(1).orElseThrow();
        var landing = plan.phase(4).orElseThrow();
        require(plan.phase(2).orElseThrow().model().equals(volumeModel),
                "the eligible phase uses the Volume model");
        var sequence = plan.smoothingRevision().orElseThrow();
        var output = new Revision(sequence.identity(), sequence.revision() + 1);
        var permission = new Revision(8, 1);
        var transfer = new PlanSmoothing.Input(sequence, permission, output, List.of(1L),
                                               List.of(2L), true, 1 << 20, 1024);
        require(plan.smooth(transfer).status() == Status.REFUSED && plan.report().equals(planning),
                "a transfer model is outside the host smoothing permission");
        var extra = new PlanSmoothing.Input(sequence, permission, output, List.of(2L), List.of(3L),
                                            true, 1 << 20, 1024);
        require(plan.smooth(extra).status() == Status.MEMORY_LIMIT &&
                    plan.report().equals(planning),
                "explicit and automatic junctions share a boundary count");
        var limited = new PlanSmoothing.Input(sequence, permission, output, List.of(2L),
                                              List.of(2L), true, 1 << 20, 24);
        require(plan.smooth(limited).status() == Status.MEMORY_LIMIT &&
                    plan.report().equals(planning),
                "mandatory boundaries are charged to the conversion quota");
        var valid = new PlanSmoothing.Input(sequence, permission, output, List.of(2L), List.of(2L),
                                            true, 1 << 20, 1024);
        world.refuseTransfer = true;
        var collision = plan.smooth(valid);
        require(collision.status() == Status.REFUSED && !collision.committed() &&
                    plan.report().equals(planning),
                "transfer validation protects the old proposal");
        world.refuseTransfer = false;
        var smooth = plan.smooth(valid);
        require(smooth.status() == Status.READY && smooth.committed() && smooth.changed() &&
                    smooth.completedPasses() == 2 && smooth.work() <= valid.work() &&
                    plan.report().phases() == 5 && plan.report().duration() == planning.duration(),
                "only the eligible air legs are shortened");
        require(plan.phase(1).orElseThrow().equals(takeoff) &&
                    plan.phase(3).orElseThrow().equals(landing) &&
                    plan.phase(2).orElseThrow().duration() == 4,
                "the port phases and their times survive the chain");
    }

    private static void journey(MixedPlanner planner, boolean stop, FrameCase mode,
                                boolean smoothing) {
        journey(planner, stop, mode, smoothing, false);
    }

    private static String journey(MixedPlanner planner, boolean stop, FrameCase mode,
                                  boolean smoothing, boolean resolved) {
        var request = orient(fixture(4096, 4_000_000, 4), mode);
        if (smoothing) {
            request = smoothingFixture(request);
        }
        var ground = request.ground();
        var world = new Host();
        world.localBounds = request.volume().domain().localBounds();
        var trace = new StringBuilder(mode.name());
        try (var plan = resolved ? openResolved(request, world, mode, smoothing)
                        : smoothing
                            ? openSmoothed(planner, request, world, mode)
                            : switch (mode) {
                                  case TRANSLATED -> planner.open(request, world, world::classify);
                                  case CARDINAL ->
                                      planner.open(request, world, world::classify, CARDINAL);
                                  case NONCARDINAL ->
                                      planner.open(request, world, world::classify, NONCARDINAL);
                              }) {
            int classified = world.classifications;
            int sampled = world.samples;
            var report = plan.report();
            for (int i = 0; report.status() == Status.PLANNING && i < 128; ++i) {
                report = plan.advance(32);
            }
            require(report.status() == Status.READY, "mixed proposal is prepared");
            if (smoothing) {
                smoothMixed(plan, world, report,
                            request.volume().moves().getFirst().movement().model());
                report = plan.report();
            }
            double duration = smoothing ? 12 : 10;
            require(report.phases() == MODELS.size() && report.duration() == duration &&
                        report.cost() == duration,
                    "same five mixed phases as C");
            trace.append(' ')
                .append(classified)
                .append(' ')
                .append(sampled)
                .append(' ')
                .append(ParityTrace.units(report.cost()))
                .append(' ')
                .append(ParityTrace.units(report.duration()));
            var previous = ground.start();
            for (int i = 0; i < MODELS.size(); ++i) {
                var phase = plan.phase(i).orElseThrow();
                long expectedModel =
                    i == 2 ? request.volume().moves().getFirst().movement().model().identity()
                           : MODELS.get(i);
                require(phase.model().identity() == expectedModel &&
                            phase.initial().equals(previous),
                        "exact world-space phase continuity and model identity");
                if (i == 2 && mode != FrameCase.TRANSLATED) {
                    // Independent world-space oracles for the two declared frames.
                    double vx = mode == FrameCase.CARDINAL ? 1 : .6;
                    double vz = mode == FrameCase.CARDINAL ? 0 : -.8;
                    require(near(phase.initial().position(), new Vec3(4, 3, 0)) &&
                                near(phase.terminal().position(), new Vec3(12, 3, 0)) &&
                                near(phase.initial().velocity(), new Vec3(vx, 1, vz)) &&
                                near(phase.terminal().velocity(), new Vec3(vx, -1, vz)),
                            "world positions and velocities agree with the rotation oracle");
                }
                trace.append(' ')
                    .append(phase.model().identity())
                    .append(' ')
                    .append(ParityTrace.units(phase.duration()));
                ParityTrace.vector(trace, phase.terminal().position());
                ParityTrace.vector(trace, phase.terminal().velocity());
                trace.append(' ').append(phase.terminal().support().orElse(0));
                previous = phase.terminal();
            }
            require(previous.equals(ground.goal()), "exact terminal anchor");

            var host = new ExecutionDriver(ground.body(), ground.world(), ground.start());
            var execution = plan.admit(EXECUTION);
            int transitions = 0;
            boolean uncertain = false;
            long commands = 0;
            for (int tick = 0; tick < 128; ++tick) {
                var proposal = execution.propose(host.current, STEP);
                var command = proposal.command().orElseThrow();
                require(command.sequence() == ++commands, "ordered mixed command sequences");
                require(command.execution().equals(EXECUTION) &&
                            proposal.report().authority() == Authority.UNKNOWN,
                        "same authority across the journey");
                if (command.kind() == CommandKind.TRANSITION) {
                    require(near(host.current.state().position(),
                                 command.phase().initial().position()) &&
                                near(host.current.state().velocity(),
                                     command.phase().initial().velocity()),
                            "junction uses observed world position and velocity");
                    ++transitions;
                }
                var applied = host.apply(command, references(execution, command),
                                         MixedContract::observeContact);
                if (stop && !uncertain && command.kind() == CommandKind.ADVANCE &&
                    command.phase().model().identity() == 5) {
                    uncertain = true;
                    var unknown =
                        new Receipt(command.execution(), command.sequence(), Disposition.UNKNOWN,
                                    Issue.NONE, Status.READY, Optional.empty());
                    require(execution.acknowledge(unknown).authority() == Authority.UNKNOWN,
                            "unknown receipt pins mixed authority");
                    expectRetained(plan);
                    require(execution.requestInterruption().interruptionRequested() &&
                                execution.propose(host.current, STEP).command().isEmpty(),
                            "stop waits without replay");
                }
                var after = execution.acknowledge(applied);
                if (after.phase() == MovementExecution.Phase.INTERRUPTED ||
                    after.phase() == MovementExecution.Phase.COMPLETED) {
                    break;
                }
            }
            var settled = execution.report();
            require(settled.authority() == Authority.FREE && host.current.owner().isEmpty() &&
                        classified > 0 && classified == world.classifications && sampled > 0 &&
                        sampled == world.samples && world.validations > 0,
                    "construction queries end while swept validation remains live");
            if (stop) {
                require(uncertain && settled.phase() == MovementExecution.Phase.INTERRUPTED &&
                            settled.arrival().isEmpty() && transitions == 2,
                        "interrupted while airborne");
            } else {
                var arrival = settled.arrival().orElseThrow();
                require(transitions == 4 && arrival.equals(host.current) &&
                            arrival.time() == report.duration() &&
                            Math.abs(arrival.state().position().x() -
                                     ground.goal().position().x()) < ERROR &&
                            arrival.state().support().equals(ground.goal().support()),
                        "observed landing and arrival");
                trace.append(" ARRIVED ")
                    .append(transitions)
                    .append(' ')
                    .append(commands)
                    .append(' ')
                    .append(ParityTrace.units(arrival.time()));
                ParityTrace.vector(trace, arrival.state().position());
                ParityTrace.vector(trace, arrival.state().velocity());
                trace.append(' ').append(arrival.state().support().orElse(0));
            }
        }
        return trace.toString();
    }

    private static NavigationProfile resolve(MixedRequest request) {
        return resolve(request, false);
    }

    private static NavigationProfile resolve(MixedRequest request, boolean smoothing) {
        return resolve(request, smoothing, null);
    }

    private static NavigationProfile resolve(MixedRequest request, boolean smoothing,
                                             Policy orientation) {
        return resolve(request, smoothing, orientation, null);
    }

    private static NavigationProfile resolve(MixedRequest request, boolean smoothing,
                                             Policy orientation, RepairSettings repair) {
        return resolve(request, smoothing, orientation, repair, null);
    }

    private static NavigationProfile resolve(MixedRequest request, boolean smoothing,
                                             Policy orientation, RepairSettings repair,
                                             MovementRequest.Policy movementPolicy) {
        return resolve(request, smoothing, orientation, repair, movementPolicy, null);
    }

    private static NavigationProfile resolve(MixedRequest request, boolean smoothing,
                                             Policy orientation, RepairSettings repair,
                                             MovementRequest.Policy movementPolicy,
                                             NavigationSections.Policy sectionPolicy) {
        var ground = request.ground();
        var caps = ground.limits();
        var settings = ground.settings();
        var air = request.volume().moves().getFirst();
        var builder =
            NavigationProfile.profile()
                .routing(settings.strategy())
                .execution(new PreparationSettings(settings.positionError(),
                                                   settings.velocityError(), settings.timeError(),
                                                   settings.maximumStep()))
                .limits(new NavigationProfile.Limits(
                    caps.searchStates(), caps.queueEntries(), caps.searchBytes(), caps.pathBytes(),
                    caps.checkBytes(), caps.sequencePhases(), caps.sequenceScratchBytes(),
                    caps.sequenceBytes(), caps.samplingBytes()))
                .movements(
                    List.of(
                        new NamedMove("ground", ground.moves().getFirst(), OptionalDouble.empty()),
                        new NamedMove("volume", air.movement(),
                                      OptionalDouble.of(air.maximumControlAcceleration())),
                        new NamedMove("out", request.departure().transfer(), OptionalDouble.empty(),
                                      orientation != null),
                        new NamedMove("in", request.arrival().transfer(), OptionalDouble.empty(),
                                      orientation != null),
                        new NamedMove("private",
                                      move(7, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY, 5),
                                      OptionalDouble.empty())),
                    List.of("ground", "volume", "out", "in"));
        if (smoothing) {
            builder.smoothing(smoothingSettings());
        }
        if (orientation != null) {
            builder.orientedFollowing(orientation);
        }
        if (repair != null) {
            builder.repair(repair);
        }
        if (movementPolicy != null)
            builder.movementRequestPolicy(movementPolicy);
        if (sectionPolicy != null)
            builder.requestPolicy(sectionPolicy);
        return builder.resolve(new Revision(12, 1), new Revision(11, 1),
                               new SetupLimits(2048, 4096, 5, 64, 8192, 8192));
    }

    private static ProfilePort select(Port port, String key, double duration) {
        return new ProfilePort(port.ground(), port.volume(), key, duration);
    }

    private static void revisable(FrameCase frame, IncrementalStrategy strategy) {
        var request = orient(fixture(4096, 4_000_000, 4), frame);
        var ground = request.ground();
        var source = new Revision(70, 1);
        var graph = new Revision(71, 1);
        var revisions = new SessionRevisions(source, graph);
        var snapshot = new Host();
        snapshot.localBounds = request.volume().domain().localBounds();
        var live = new Host();
        var blocked = new Host();
        blocked.refuseTransfer = true;
        var reopened = new Host();
        var limits = AttemptLimits.from(ground.limits());
        var repair = new RepairSettings(new Revision(12, 2), strategy, 1 << 20, 4);
        try (var profile = resolve(request, false, null, repair);
             var session = chain(profile, request, frame)
                               .openSession(ground.request(), revisions, snapshot,
                                            snapshot::classify, live::validate, limits)) {
            profile.close();
            var original = settle(session);
            var ports = session.ports();
            require(original.plan().status() == Status.READY &&
                        original.plan().phases() == MODELS.size() &&
                        ports.source().equals(source) && original.source().equals(source) &&
                        session.canonicalRange().isEmpty(),
                    "mixed session and sparse source " + original);
            var ids = new long[] {ports.departure().from(), ports.departure().target(),
                                  ports.arrival().from(), ports.arrival().target()};
            var path = new long[Math.toIntExact(original.plan().phases() + 1)];
            require(session.copyPath(path, 4096).status() == Status.READY && path[1] == ids[0] &&
                        path[2] == ids[1] && path[3] == ids[2] && path[4] == ids[3],
                    "published crossing endpoints match the canonical path order");
            int initialValidations = snapshot.validations;
            var world2 = new Revision(ground.world().identity(), 2);
            var graph2 = new Revision(graph.identity(), 2);
            var request2 = new Revision(ground.request().identity(), 2);
            var closure = new Change(source, graph, graph2, request2, world2, 4_000_000, 4096);
            var foreign = new Change(new Revision(source.identity(), 2), graph, graph2, request2,
                                     world2, 4_000_000, 4096);
            var restart = session.repair(foreign, ids, blocked::validate);
            require(!restart.committed() &&
                        restart.disposition() == NavigationSession.Disposition.RESTART_REQUIRED &&
                        blocked.validations == 0,
                    "changed canonical source requires a restart");
            var capped = session.repair(closure, new long[5], blocked::validate);
            require(!capped.committed() && capped.status() == Status.MEMORY_LIMIT,
                    "profile change quota");
            var driver = new ExecutionDriver(ground.body(), ground.world(), ground.start());
            require(session.admit(EXECUTION, 4096).committed(), "first execution admitted");
            var begin = session.propose(driver.current, STEP).command().orElseThrow();
            var applied = driver.apply(begin, null);
            session.acknowledge(new Receipt(EXECUTION, begin.sequence(), Disposition.UNKNOWN,
                                            Issue.NONE, Status.READY, Optional.empty()));
            var adopted = session.repair(closure, ids, blocked::validate);
            require(adopted.committed() && adopted.session().snapshotWorld().equals(world2) &&
                        adopted.session().liveWorld().equals(ground.world()),
                    "snapshot changes independently");
            live.refuseTransfer = true;
            require(session.publishWorld(world2) == Status.READY &&
                        settle(session).plan().status() == Status.NO_PATH &&
                        blocked.validations > 0 && snapshot.validations == initialValidations,
                    "closed crossings produce no path and retire the previous snapshot");
            var waiting = session.propose(driver.current, STEP);
            require(waiting.command().isEmpty() &&
                        waiting.report().pendingSequence() == begin.sequence(),
                    "repair neither replaces nor reissues the uncertain command");
            session.acknowledge(applied);
            driver.revise();
            session.requestInterruption();
            var stop = session.propose(driver.current, STEP).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT && stop.execution().equals(EXECUTION),
                    "original owner stops");
            require(session.acknowledge(driver.apply(stop, null)).authority() == Authority.FREE,
                    "only the stop receipt releases the body");
            var world3 = new Revision(world2.identity(), 3);
            var opening =
                new Change(source, graph2, new Revision(graph.identity(), 3),
                           new Revision(ground.request().identity(), 3), world3, 4_000_000, 4096);
            live.refuseTransfer = false;
            require(session.publishWorld(world3) == Status.READY &&
                        session.repair(opening, ids, reopened::validate).committed(),
                    "reopen the same ports");
            var restored = settle(session);
            require(restored.plan().status() == Status.READY &&
                        restored.plan().cost() == original.plan().cost() &&
                        restored.episode() == 3 && session.ports().equals(ports),
                    "reopened route and stable ports");
            driver.revise();
            var successor = new Revision(EXECUTION.identity(), 2);
            require(session.admit(successor, 4096).committed(),
                    "reopened route admits a fresh explicit grant");
            for (int tick = 0; tick < 128; ++tick) {
                var proposal = session.propose(driver.current, STEP);
                var command = proposal.command().orElseThrow(() -> new AssertionError(proposal));
                var sample =
                    command.kind() == CommandKind.ADVANCE
                        ? session.samplePending(command.sequence(), command.before().source(), 4096)
                              .references()
                              .orElseThrow()
                        : null;
                var receipt = driver.apply(command, sample, MixedContract::observeContact);
                var report = session.acknowledge(receipt);
                if (report.phase() == MovementExecution.Phase.COMPLETED) {
                    var arrival = report.arrival().orElseThrow();
                    require(near(arrival.state().position(), ground.goal().position()) &&
                                arrival.state().support().equals(ground.goal().support()) &&
                                arrival.owner().isEmpty(),
                            "reopened mixed arrival observed");
                    return;
                }
            }
            throw new AssertionError("Reopened mixed route did not settle");
        }
    }

    private static NavigationSession.Report settle(NavigationSession session) {
        var report = session.report();
        for (int slice = 0; report.plan().status() == Status.PLANNING && slice < 128; ++slice) {
            report = session.advance(32);
        }
        return report;
    }

    static void requestProfile() { requestProfile(false); }
    static void movementRequestProfile() { requestProfile(true); }
    static void sectionRequestProfile(NavigationSections sections, Status expected) {
        requestProfile(false, sections, expected);
    }
    private static void requestProfile(boolean movementOverrides) {
        requestProfile(movementOverrides, null, Status.READY);
    }
    private static void requestProfile(boolean movementOverrides, NavigationSections sections,
                                       Status expected) {
        var request = fixture(4096, 4_000_000, 4);
        var move = request.volume().moves().getFirst().movement().model();
        var updatedModel = new Revision(move.identity(), move.revision() + 1);
        var world = new Host();
        world.localBounds = request.volume().domain().localBounds();
        boolean resolved = false;
        try (var parent =
                 sections != null
                     ? resolve(request, false, null, null, null, SectionRequestContract.ALL)
                 : movementOverrides ? resolve(request, false, null, null,
                                               new MovementRequest.Policy(true, true, true))
                                     : resolve(request);
             var child = sections != null
                             ? parent.forRequest(SectionRequestContract.navigation(false), sections,
                                                 SectionRequestContract.LIMITS)
                         : movementOverrides
                             ? parent.forRequest(
                                   MovementRequestContract.navigation(false),
                                   MovementRequestContract.costOverride("volume", updatedModel),
                                   MovementRequestContract.LIMITS)
                             : parent.forRequest(
                                   new NavigationRequest(new Revision(203, 1), Optional.empty(),
                                                         Optional.empty(), OptionalLong.empty()),
                                   new NavigationRequest.Limits(8192, 128, 4, 64, 4, 0))) {
            resolved = true;
            parent.close();
            try (var plan = chain(child, request)
                                .open(request.ground().request(), world, world::classify,
                                      AttemptLimits.from(request.ground().limits()))) {
                child.close();
                var report = plan.report();
                for (int step = 0; step < 128 && report.status() == Status.PLANNING; ++step)
                    report = plan.advance(64);
                if (expected != Status.READY) {
                    require(report.status() == expected,
                            "typed sequence cap changes preparation: " + report);
                    return;
                }
                require(report.status() == Status.READY && report.phases() == MODELS.size(),
                        "mixed chain uses shared request snapshot after parent closure");
                if (movementOverrides) {
                    boolean found = false;
                    for (long i = 0; i < report.phases(); ++i) {
                        var phase = plan.phase(i).orElseThrow();
                        if (phase.model().identity() == move.identity()) {
                            found = true;
                            require(phase.model().equals(updatedModel) && phase.cost() == 0,
                                    "mixed Volume phase applies the resolved objective");
                        }
                    }
                    require(found, "mixed path retains its Volume segment");
                }
            }
        } catch (PlanningException failure) {
            if (expected == Status.READY)
                throw failure;
            require(resolved && failure.report().status() == expected,
                    "section resolved before preparation refusal: " + failure.report());
        }
    }

    private static MixedNavigation.Request chain(NavigationProfile profile, MixedRequest request) {
        var ground = request.ground();
        var air = request.volume();
        var caps = ground.limits();
        var settings = ground.settings();
        var geometry = new VolumeGeometry(air.domain(), air.variants(), air.temporaryBytes(),
                                          air.retainedBytes(), air.cells(), air.sourceBytes(),
                                          air.sourceScratchBytes(), air.proposalsPerState());
        return new MixedNavigation()
            .agent(ground.body())
            .usingProfile(profile)
            .in(new MixedNavigation.World(ground.world(), ground.mesh(), geometry,
                                          ground.gravity()))
            .groundSource(new NavigationProfile.GroundSource(
                settings.edgeSpacing(), settings.projectionDistance(), caps.sourceStates(),
                caps.sourceBytes()))
            .groundMovements(List.of("ground"))
            .volumeMovements(List.of("volume"))
            .through(select(request.departure(), "out", request.departure().transfer().duration()),
                     select(request.arrival(), "in", request.arrival().transfer().duration()))
            .from(ground.start())
            .goal(ground.goal());
    }

    private static NavigationPlan openResolved(MixedRequest request, Host host, FrameCase mode,
                                               boolean smoothing) {
        try (var profile = resolve(request, smoothing)) {
            var chain = chain(profile, request, mode);
            return chain.open(request.ground().request(), host, host::classify,
                              AttemptLimits.from(request.ground().limits()));
        }
    }

    private static MixedNavigation.Request chain(NavigationProfile profile, MixedRequest request,
                                                 FrameCase mode) {
        var chain = chain(profile, request);
        return switch (mode) {
            case CARDINAL -> chain.volumeFrame(CARDINAL);
            case NONCARDINAL -> chain.volumeFrame(NONCARDINAL);
            case TRANSLATED -> chain;
        };
    }

    private static void oriented(FrameCase mode) {
        var base = orient(fixture(4096, 4_000_000, 4), mode);
        var air = base.volume();
        var posedAir =
            new Volume(air.domain(), List.of(new Variant(ZERO, 12)), air.moves(),
                       air.temporaryBytes(), air.retainedBytes(), air.cells(), air.sourceBytes(),
                       air.sourceScratchBytes(), air.proposalsPerState());
        var request = new MixedRequest(base.ground(), posedAir, posePort(base.departure()),
                                       posePort(base.arrival()));
        var ground = request.ground();
        var limits = AttemptLimits.from(ground.limits());
        var world = new Host();
        world.localBounds = air.domain().localBounds();
        var policy = OrientedFollowingContract.fixedPosePolicy();
        var samples = new int[2];
        var binding = OrientedFollowingContract.fixedPoseBinding((pose, time, available) -> {
            boolean departure = pose.model().identity() == 4;
            require(departure || pose.model().identity() == 6, "the port model owns its pose");
            var initial = departure ? ground(3).position() : new Vec3(12, 3, 0);
            var terminal = departure ? new Vec3(4, 3, 0) : ground(13).position();
            require(near(pose.initial().position(), initial) &&
                        near(pose.terminal().position(), terminal),
                    "pose receives the same world positions in " + mode);
            ++samples[departure ? 0 : 1];
            return new PoseSample(
                Status.READY, portPose(pose.initial(), pose.terminal(), pose.duration(), time), 1);
        });
        try (var profile = resolve(request, false, policy)) {
            var chain = chain(profile, request, mode);
            rejectResolved(chain, ground.request(), world, limits, Status.UNSUPPORTED);
            try (var unexpected = chain.openOriented(
                     ground.request(), world, world::classify, limits,
                     new Binding(
                         new Revision(policy.frame().identity(), policy.frame().revision() + 1),
                         binding.host(), binding.pose(), binding.maximumWireBytes()))) {
                throw new AssertionError("Unexpected mixed frame binding " + unexpected.report());
            } catch (PlanningException failure) {
                require(failure.report().status() == Status.STALE, "stale orientation binding");
            }
            require(world.samples == 0 && world.classifications == 0,
                    "binding refusal precedes geometry");
            try (var plan = chain.openOriented(ground.request(), world, world::classify, limits,
                                               binding)) {
                profile.close();
                var report = plan.report();
                for (int step = 0; report.status() == Status.PLANNING && step < 128; ++step) {
                    report = plan.advance(32);
                }
                require(report.status() == Status.READY && report.phases() == MODELS.size() &&
                            samples[0] > 0 && samples[1] > 0,
                        "prepared both posed ports in " + mode + ": " + report);
                int plannedDeparture = samples[0], plannedArrival = samples[1];
                var guide = plan.followingGuide().orElseThrow();
                var admitted = plan.follow(new PathFollowing.Request(
                    new PathFollowing.Permissions(guide, new Revision(13, 1), List.of(0L),
                                                  List.of()),
                    new Revision(14, 1), EXECUTION, 4096, 4096, 65_536));
                require(admitted.committed() && admitted.status() == Status.READY,
                        "admitted mixed guide " + admitted);
                var execution = admitted.execution().orElseThrow();
                var driver = new ExecutionDriver(ground.body(), ground.world(), ground.start());
                for (int tick = 0; tick < 128; ++tick) {
                    var proposal = execution.propose(driver.current, STEP);
                    var command = proposal.command().orElseThrow(
                        ()
                            -> new AssertionError("Oriented mixed execution " + mode + ": " +
                                                  proposal));
                    var reference = references(execution, command);
                    var applied = driver.apply(command, reference, state -> {
                        var phase = command.phase();
                        var pose = portPose(phase.initial(), phase.terminal(), phase.duration(),
                                            command.end());
                        require(pose == reference.end().hostState(),
                                "sampled pose and host observation agree");
                        return observeContact(
                            new State(state.position(), state.velocity(), state.support(), pose));
                    });
                    if (execution.acknowledge(applied).phase() ==
                        MovementExecution.Phase.COMPLETED) {
                        break;
                    }
                }
                var arrived = execution.report().arrival().orElseThrow().state();
                require(near(arrived.position(), ground.goal().position()) &&
                            arrived.support().equals(ground.goal().support()) &&
                            arrived.hostState() == ground.goal().hostState() &&
                            samples[0] > plannedDeparture && samples[1] > plannedArrival,
                        "execution replays both port poses through observed arrival");
            }
        }
        if (mode == FrameCase.TRANSLATED) {
            orientedSession(request, policy);
        }
    }

    private static void orientedSession(MixedRequest request, Policy policy) {
        var snapshot = new Host();
        var live = new Host();
        var revised = new Host();
        var calls = new int[3];
        var binding = OrientedFollowingContract.fixedPoseBinding((pose, time, available) -> {
            ++calls[2];
            return new PoseSample(
                Status.READY, portPose(pose.initial(), pose.terminal(), pose.duration(), time), 1);
        });
        var source = new Revision(70, 1);
        var graph = new Revision(71, 1);
        var repair =
            new RepairSettings(new Revision(12, 2), IncrementalStrategy.D_STAR_LITE, 1 << 20, 4);
        var limits = AttemptLimits.from(request.ground().limits());
        try (var profile = resolve(request, false, policy, repair);
             var session =
                 chain(profile, request)
                     .openSession(request.ground().request(), new SessionRevisions(source, graph),
                                  snapshot, snapshot::classify, live::validate, limits,
                                  new SessionBinding(binding, (pose, time, available) -> {
                                      ++calls[0];
                                      return new PoseSample(Status.READY,
                                                            portPose(pose.initial(),
                                                                     pose.terminal(),
                                                                     pose.duration(), time),
                                                            1);
                                  }))) {
            var initial = settle(session);
            require(initial.plan().status() == Status.READY && calls[0] > 0 && calls[2] > 0,
                    "search uses the snapshot pose and preparation uses the live pose " + initial);
            int previous = calls[0];
            int previousLive = calls[2];
            var ports = session.ports();
            var ids = new long[] {ports.departure().from(), ports.departure().target(),
                                  ports.arrival().from(), ports.arrival().target()};
            var world = new Revision(request.ground().world().identity(), 2);
            var change = new Change(source, graph, new Revision(graph.identity(), 2),
                                    new Revision(request.ground().request().identity(), 2), world,
                                    4_000_000, 4096);
            var missingPose = session.repair(change, ids, revised::validate);
            require(missingPose.status() == Status.UNSUPPORTED && !missingPose.committed(),
                    "pose-dependent profile requires a pose for every replacement snapshot");
            require(session.publishWorld(world) == Status.READY &&
                        session
                            .repair(change, ids, revised::validate,
                                    (pose, time, available) -> {
                                        ++calls[1];
                                        return new PoseSample(Status.READY,
                                                              portPose(pose.initial(),
                                                                       pose.terminal(),
                                                                       pose.duration(), time),
                                                              1);
                                    })
                            .committed(),
                    "replacement validator and pose adopt together");
            require(settle(session).plan().status() == Status.READY && calls[0] == previous &&
                        calls[1] > 0 && calls[2] > previousLive,
                    "repair uses the replacement snapshot and prepares in the live world");
        }
    }

    private static Port posePort(Port port) {
        var air = port.volume();
        return new Port(port.ground(), new State(air.position(), air.velocity(), air.support(), 12),
                        port.transfer());
    }

    private static long portPose(State from, State to, double duration, double time) {
        return Math.round(from.hostState() + (to.hostState() - from.hostState()) * time / duration);
    }

    static String parity(MixedPlanner planner, String scenario) {
        var frame = FrameCase.valueOf(scenario);
        var direct = journey(planner, false, frame, false, false);
        var resolved = journey(planner, false, frame, false, true);
        require(direct.equals(resolved), "direct and resolved Mixed traces agree through arrival");
        return direct;
    }

    private static void profileFailures() {
        var request = fixture(4096, 4_000_000, 4);
        var revision = request.ground().request();
        var limits = AttemptLimits.from(request.ground().limits());
        var host = new Host();
        try (var profile = resolve(request)) {
            var arrival = select(request.arrival(), "in", 2);
            var requestChain = chain(profile, request);
            rejectResolved(requestChain.volumeMovements(List.of("unknown")), revision, host, limits,
                           Status.INVALID);
            requestChain.volumeMovements(List.of("volume"));
            rejectResolved(requestChain.through(select(request.departure(), "private", 2), arrival),
                           revision, host, limits, Status.INVALID);
            rejectResolved(requestChain.through(select(request.departure(), "out", 1), arrival),
                           revision, host, limits, Status.INVALID);
            rejectResolved(
                chain(profile, request).through(select(request.departure(), "out", 0), arrival),
                revision, host, limits, Status.INVALID);
            rejectResolved(chain(profile, request).groundMovements(List.of("ground", "ground")),
                           revision, host, limits, Status.INVALID);
            var ground = request.ground();
            var oversized = new NavigationProfile.GroundSource(
                ground.settings().edgeSpacing(), ground.settings().projectionDistance(),
                ground.limits().sourceStates(), Long.MAX_VALUE);
            rejectResolved(chain(profile, request).groundSource(oversized), revision, host, limits,
                           Status.MEMORY_LIMIT);
            var empty = new Host();
            try (var plan = chain(profile, request)
                                .groundMovements(List.of())
                                .open(revision, empty, empty::classify, limits)) {
                var report = plan.report();
                for (int i = 0; i < 128 && report.status() == Status.PLANNING; ++i)
                    report = plan.advance(32);
                require(report.status() == Status.NO_PATH && report.phases() == 0,
                        "an empty Ground role activates no catalogue movements");
            }
            var valid = chain(profile, request);
            int samples = host.samples;
            try (var unexpected = valid.openSession(
                     revision, new SessionRevisions(new Revision(70, 1), new Revision(71, 1)), host,
                     host::classify, host::validate, limits)) {
                throw new AssertionError("Expected missing repair profile refusal " +
                                         unexpected.report());
            } catch (PlanningException failure) {
                require(failure.report().status() == Status.UNSUPPORTED && host.samples == samples,
                        "mixed session requires a resolved repair strategy before geometry");
            }
            rejectResolved(valid, revision, host,
                           new AttemptLimits(0, limits.inputBytes(), limits.meshTemporaryBytes(),
                                             limits.meshRetainedBytes(), limits.meshCells()),
                           Status.WORK_LIMIT);
            rejectResolved(valid, revision, host,
                           new AttemptLimits(limits.work(), 1, limits.meshTemporaryBytes(),
                                             limits.meshRetainedBytes(), limits.meshCells()),
                           Status.MEMORY_LIMIT);
            exactProfileOpening(valid, revision, limits);
            host.refuseTransfer = true;
            try (var plan = valid.open(revision, host, host::classify, limits)) {
                var report = plan.report();
                for (int i = 0; report.status() == Status.PLANNING && i < 128; ++i) {
                    report = plan.advance(32);
                }
                require(report.status() == Status.NO_PATH && report.phases() == 0,
                        "profile does not bypass port physics");
            }
        }
    }

    private static void exactProfileOpening(MixedNavigation.Request chain, Revision revision,
                                            AttemptLimits limits) {
        long work;
        var baseline = new Host();
        try (var plan = chain.open(revision, baseline, baseline::classify, limits)) {
            require(plan.report().status() == Status.PLANNING && baseline.classifications > 0,
                    "real mixed opening establishes its quota");
            work = plan.report().work();
        }
        var exact = new AttemptLimits(work, limits.inputBytes(), limits.meshTemporaryBytes(),
                                      limits.meshRetainedBytes(), limits.meshCells());
        var accepted = new Host();
        try (var plan = chain.open(revision, accepted, accepted::classify, exact)) {
            require(plan.report().status() == Status.PLANNING && plan.report().work() == work,
                    "mixed opening accepts exactly its measured work");
        }
        var reduced = new AttemptLimits(work - 1, limits.inputBytes(), limits.meshTemporaryBytes(),
                                        limits.meshRetainedBytes(), limits.meshCells());
        var refused = new Host();
        try (var unexpected = chain.open(revision, refused, refused::classify, reduced)) {
            throw new AssertionError("Published a mixed plan without its full opening grant");
        } catch (PlanningException failure) {
            require(failure.report().status() == Status.WORK_LIMIT,
                    "one credit short refuses the mixed opening");
        }
    }

    private static void rejectResolved(MixedNavigation.Request chain, Revision revision, Host host,
                                       AttemptLimits limits, Status expected) {
        try (var unexpected = chain.open(revision, host, host::classify, limits)) {
            throw new AssertionError("Expected profile refusal " + expected + ", got " +
                                     unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == expected,
                    "mixed profile refusal " + expected + ", got " + error.report());
        }
        require(host.samples == 0 && host.classifications == 0 && host.validations == 0,
                "refusal precedes host queries");
    }

    private static void frameFailures(MixedPlanner planner) {
        var request = orient(fixture(4096, 4_000_000, 4), FrameCase.NONCARDINAL);
        rejectFrame(planner, request, new PlacementRotation(0, ZERO, 0, 0), Status.INVALID);
        rejectFrame(planner, request, new PlacementRotation(2, new Vec3(0, 1, 0), -1, 0),
                    Status.INVALID);
        var wrong = new Port(request.arrival().ground(), ground(4), request.arrival().transfer());
        rejectFrame(
            planner,
            new MixedRequest(request.ground(), request.volume(), request.departure(), wrong),
            NONCARDINAL, Status.INVALID);
        rejectFrame(planner, request, new PlacementRotation(2, new Vec3(0, 1, 0), 1e-10, 0),
                    Status.NUMERIC_RANGE);
        var precision = withFrame(
            request, new Vec3(4, 2, 2), request.volume().domain().localBounds(),
            new Vec3(0x1p-52, 1, 0), request.arrival().volume().position(),
            request.departure().volume().velocity(), request.arrival().volume().velocity());
        rejectFrame(planner, precision, new PlacementRotation(2, new Vec3(0, 1, 0), 0, 1e-12),
                    Status.NUMERIC_RANGE);
        rejectFrame(planner, orient(fixture(4096, 9, 4), FrameCase.CARDINAL), CARDINAL,
                    Status.WORK_LIMIT);
        rejectFrame(planner, orient(fixture(1, 4_000_000, 4), FrameCase.CARDINAL), CARDINAL,
                    Status.MEMORY_LIMIT);
    }

    private static void rejectFrame(MixedPlanner planner, MixedRequest request,
                                    PlacementRotation frame, Status expected) {
        var host = new Host();
        host.localBounds = request.volume().domain().localBounds();
        try (var plan = planner.open(request, host, host::classify, frame)) {
            var report = plan.report();
            for (int i = 0; report.status() == Status.PLANNING && i < 128; ++i) {
                report = plan.advance(32);
            }
            require(report.status() == expected && report.phases() == 0,
                    "expected frame failure " + expected + " got " + report);
        } catch (PlanningException refusal) {
            require(refusal.report().status() == expected,
                    "expected frame failure " + expected + " got " + refusal.report());
        }
        if (expected == Status.INVALID || expected == Status.MEMORY_LIMIT ||
            expected == Status.WORK_LIMIT) {
            require(host.samples == 0 && host.classifications == 0,
                    "frame and quota preflight precede host queries");
        }
    }

    private static void failures(MixedPlanner planner) {
        var host = new Host();
        reject(planner, fixture(1, 4_000_000, 4), host, Status.MEMORY_LIMIT, null);
        reject(planner, fixture(4096, 4_000_000, 3), host, Status.MEMORY_LIMIT, null);
        reject(planner, fixture(4096, 4, 4), host, Status.WORK_LIMIT, null);
        require(host.samples == 0 && host.classifications == 0, "preflight before host queries");
        var compactHost = new Host();
        try (var plan = planner.open(fixture(2048, 4_000_000, 4), compactHost,
                                     compactHost::classify)) {
            require(plan.report().status() == Status.PLANNING,
                    "direct admission keeps the compact input cap through profile assembly");
        }
        var request = fixture(4096, 4_000_000, 4);
        var wrong =
            new Port(request.departure().ground(), ground(4), request.departure().transfer());
        reject(planner,
               new MixedRequest(request.ground(), request.volume(), wrong, request.arrival()), host,
               Status.INVALID, null);
        host.classifyFailure = new IllegalStateException("classifier failed");
        reject(planner, request, host, Status.CALLBACK_FAILURE, host.classifyFailure);
        host.classifyFailure = null;
        host.classifyStatus = Status.STALE;
        reject(planner, request, host, Status.STALE, null);
        host.classifyStatus = Status.READY;
        host.refuseTransfer = true;
        try (var plan = planner.open(request, host, host::classify)) {
            var report = plan.report();
            for (int i = 0; report.status() == Status.PLANNING && i < 128; ++i) {
                report = plan.advance(32);
            }
            require(report.status() == Status.NO_PATH && report.phases() == 0,
                    "incompatible transfer has no executable route");
        }
        sharedModelRevision(planner);
    }

    private static void sharedModelRevision(MixedPlanner planner) {
        var base = fixture(4096, 4_000_000, 5);
        var ground = base.ground();
        var first = ground.moves().getFirst();
        for (boolean conflicting : List.of(false, true)) {
            var second =
                new CubicMovement(first.model(), conflicting ? first.speed() + 1 : first.speed(),
                                  first.acceleration(), first.range(), first.maximumDuration(), 0,
                                  first.duration(), first.costPerSecond(), -0.0, first.priority(),
                                  first.metric(), first.contact(), first.endpoints());
            var request = new MixedRequest(
                new GroundRequest(ground.world(), ground.request(), ground.body(), ground.mesh(),
                                  ground.gravity(), ground.start(), ground.goal(),
                                  List.of(first, second), ground.settings(), ground.limits()),
                base.volume(), base.departure(), base.arrival());
            var host = new Host();
            if (conflicting) {
                reject(planner, request, host, Status.INVALID, null);
                require(host.classifications == 0 && host.samples == 0,
                        "one revision cannot designate distinct declarations");
            } else
                try (var plan = planner.open(request, host, host::classify)) {
                    require(plan.report().status() == Status.PLANNING ||
                                plan.report().status() == Status.READY,
                            "different generations share the same model revision");
                }
        }
    }

    private static void reject(MixedPlanner planner, MixedRequest request, Host host, Status status,
                               Throwable cause) {
        try (var unexpected = planner.open(request, host, host::classify)) {
            throw new AssertionError("Expected mixed rejection: " + status + ", got " +
                                     unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == status && error.getCause() == cause,
                    "explicit rejection " + status);
        }
    }

    private static final class Host implements GroundHost {
        int samples, classifications, validations;
        Bounds localBounds = new Bounds(ZERO, new Vec3(10, 4, 4));
        RuntimeException classifyFailure;
        Status classifyStatus = Status.READY;
        boolean refuseTransfer;

        @Override
        public Sample sample(int polygon, Vec3 point, long availableWork) {
            ++samples;
            return new Sample(Status.READY,
                              observeContact(new State(new Vec3(point.x(), .5, point.z()), ZERO,
                                                       OptionalLong.empty(), 0)),
                              1);
        }

        Classification classify(Bounds bounds, long availableWork) {
            ++classifications;
            if (classifyFailure != null) {
                throw classifyFailure;
            }
            require(bounds.equals(localBounds), "local classifier bounds");
            return new Classification(classifyStatus, Region.FREE, 1);
        }

        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds,
                                   long availableWork) {
            ++validations;
            require(body == 42, "shared body");
            boolean transfer =
                phase.initial().support().isPresent() != phase.terminal().support().isPresent();
            if (phase.initial().support().isEmpty() && phase.terminal().support().isEmpty()) {
                require(bounds.minimum().x() >= 3 && bounds.minimum().y() >= 2,
                        "world-space sweep");
            }
            var collision = phase.model().identity() == 3 &&
                                !phase.initial().support().equals(phase.terminal().support()) ||
                            refuseTransfer && transfer;
            return new Validation(collision ? Status.COLLISION : Status.READY, 1);
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
