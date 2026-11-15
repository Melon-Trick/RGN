// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.function.Supplier;
import rgn.coordination.PermitProtection;
import rgn.coordination.PhaseCoordination.Peer;
import rgn.coordination.PhaseCoordination.Permit;
import rgn.coordination.PhaseCoordination;
import rgn.dsl.GroundNavigation;
import rgn.dsl.VolumeNavigation;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceTrace;
import rgn.motion.avoidance.SeparationProof;
import rgn.motion.following.OrientedFollowing.Avoidance;
import rgn.motion.following.OrientedFollowing.Axes;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.FacingTarget;
import rgn.motion.following.OrientedFollowing.Observed;
import rgn.motion.following.OrientedFollowing.Options;
import rgn.motion.following.OrientedFollowing.Policy;
import rgn.motion.following.OrientedFollowing.PoseRequest;
import rgn.motion.following.OrientedFollowing.PoseSample;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.motion.following.OrientedFollowing.Snapshot;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing.Admission;
import rgn.motion.following.PathFollowing.Guide;
import rgn.motion.following.PathFollowing.Limits;
import rgn.motion.following.PathFollowing.Permissions;
import rgn.motion.following.PathFollowing.Request;
import rgn.motion.following.PathFollowing.Settings;
import rgn.motion.following.PathFollowing.VelocityLimits;
import rgn.motion.steering.Steering.Displacement;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.FacingSettings;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase.Coverage;
import rgn.motion.steering.SteeringPhase.Endpoint;
import rgn.motion.steering.SteeringPhase.Locomotion;
import rgn.motion.steering.SteeringPhase.Proof;
import rgn.motion.steering.SteeringPhase.Trajectory;
import rgn.movement.CubicMovement;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

final class OrientedFollowingContract {
    private static final Revision FRAME = new Revision(191, 1);
    private static final Revision EXECUTION = new Revision(192, 1);
    private static final Revision SOURCE = new Revision(195, 1);
    private static final Revision GRAPH = new Revision(196, 1);
    private static final RepairSettings REPAIR =
        new RepairSettings(new Revision(201, 1), IncrementalStrategy.LPA_STAR, 1 << 20, 512);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final double SCALE = 1_000_000;
    private static final long POSE_OFFSET = 10_000_000;

    private OrientedFollowingContract() {}

    static void run(Path library) throws Exception {
        var ground = GroundPlanner.load(library);
        var volume = VolumePlanner.load(library);
        standalone(ground, volume);
        resolvedGround(ground);
        resolvedGroundSession(ground);
        standaloneSessions(ground, volume);
        resolvedVolume();
        resolvedVolumeSession();
        sharedAvoidance(ground, volume, -1);
        sharedAvoidance(ground, volume, 0);
        sharedAvoidance(ground, volume, 1);
        sharedAvoidance(ground, volume, 2);
        sharedAvoidance(ground, volume, -1, true);
        System.out.println("Oriented following Java: independent Ground cap, Volume forecast, receipts, stale and sweep");
        System.out.println("Avoidance snapshot Java: shared Ground/Volume proposals, quotas, closure and observed stops");
        System.out.println("Phase permit Java: receipt-backed Ground/Volume peers, stale and echo reconciliation");
        System.out.println("Permit protection Java: revoke, observed endpoints, validated braking and release");
    }

    static void standalone(GroundPlanner ground, VolumePlanner volume) {
        ground(ground, false, false);
        ground(ground, true, false);
        ground(ground, false, true);
        standaloneVolume(volume);
    }

    static void standaloneSessions(GroundPlanner ground, VolumePlanner volume) {
        volume(volume);
        standaloneGroundRepair(ground);
        standaloneVolumeRepair(volume);
    }

    private static NavigationProfile.Builder profile(Options options, SearchStrategy strategy,
                                                       PreparationSettings execution,
                                                       NavigationProfile.Limits caps, CubicMovement move,
                                                       OptionalDouble control) {
        return NavigationProfile.profile().routing(strategy).execution(execution).limits(caps)
            .movements(List.of(new NavigationProfile.NamedMove("host-motion", move, control, true)), List.of("host-motion"))
            .orientedFollowing(new Policy(options.common().following(), options.axes(), options.frame(), options.avoidance()));
    }

    private static NavigationProfile groundProfile(GroundRequest request, Options options) {
        return groundProfile(request, options, null);
    }

    private static NavigationProfile groundProfile(GroundRequest request, Options options, RepairSettings repair) {
        return groundProfile(request, options, repair, null);
    }

    private static NavigationProfile groundProfile(GroundRequest request, Options options,
                                                   RepairSettings repair,
                                                   MovementRequest.Policy movementPolicy) {
        return groundProfile(request, options, repair, movementPolicy, null);
    }
    private static NavigationProfile groundProfile(GroundRequest request, Options options,
                                                   RepairSettings repair,
                                                   MovementRequest.Policy movementPolicy,
                                                   NavigationSections.Policy sectionPolicy) {
        var caps = request.limits();
        var settings = request.settings();
        var builder = profile(options, settings.strategy(),
            new PreparationSettings(settings.positionError(), settings.velocityError(),
                settings.timeError(), settings.maximumStep()),
            new NavigationProfile.Limits(caps.searchStates(), caps.queueEntries(), caps.searchBytes(), caps.pathBytes(),
                caps.checkBytes(), caps.sequencePhases(), caps.sequenceScratchBytes(), caps.sequenceBytes(), caps.samplingBytes()),
            request.moves().getFirst(), OptionalDouble.empty());
        if (repair != null) {
            builder.repair(repair);
        }
        if (movementPolicy != null)
            builder.movementRequestPolicy(movementPolicy);
        if (sectionPolicy != null)
            builder.requestPolicy(sectionPolicy);
        return builder.resolve(new Revision(199, 1), new Revision(200, 1),
            new NavigationProfile.SetupLimits(4096, 4096, 1, 32, 8192, 8192));
    }

    private static GroundNavigation.Request groundChain(GroundPlanner planner, NavigationProfile profile,
                                                         GroundRequest request) {
        var settings = request.settings();
        var caps = request.limits();
        return new GroundNavigation(planner).agent(request.body()).usingProfile(profile,
            new NavigationProfile.GroundSource(settings.edgeSpacing(), settings.projectionDistance(),
                caps.sourceStates(), caps.sourceBytes()))
            .in(new GroundNavigation.World(request.world(), request.mesh(), request.gravity()))
            .from(request.start()).goal(request.goal());
    }

    static void requestProfile(GroundPlanner planner) {
        requestProfile(planner, false);
    }
    static void movementRequestProfile(GroundPlanner planner) {
        requestProfile(planner, true);
    }
    private static void requestProfile(GroundPlanner planner, boolean movementOverrides) {
        var request = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var host = new Host(false, false, false);
        var move = request.moves().getFirst().model();
        var updatedModel = new Revision(move.identity(), move.revision() + 1);
        try (var parent = movementOverrides
                              ? groundProfile(request, options(host, 4096), null,
                                              new MovementRequest.Policy(false, true, false))
                              : groundProfile(request, options(host, 4096));
             var child = movementOverrides
                             ? parent.forRequest(MovementRequestContract.navigation(false),
                                                 MovementRequestContract.costOverride("host-motion",
                                                                                      updatedModel),
                                                 MovementRequestContract.LIMITS)
                             : parent.forRequest(
                                   new NavigationRequest(new Revision(203, 1), Optional.empty(),
                                                         Optional.empty(), OptionalLong.empty()),
                                   new NavigationRequest.Limits(8192, 128, 4, 64, 4, 128))) {
            require(child.requestReport().orElseThrow().configuration().sharedFollowingTable(),
                    "oriented following table remains shared");
            parent.close();
            try (var plan = groundChain(planner, child, request)
                                .openOriented(request.request(), new GroundContract.Host(.5),
                                              AttemptLimits.from(request.limits()),
                                              new Binding(FRAME, host, host::sample, 4096))) {
                child.close();
                var admitted =
                    prepare(plan, new Revision(203, 1), movementOverrides ? updatedModel : null);
                drive(admitted, host, request.body(), request.world(), request.start(),
                      request.goal());
            }
        }
    }

    private static NavigationSections.Following requestFollowing(Options options, long policyBytes,
                                                                 int neighbors) {
        var value = options.common().following();
        var limits = value.limits();
        var a = options.axes();
        var axes = new NavigationSections.Axes(
            Optional.ofNullable(a.radial()), Optional.ofNullable(a.tangential()), a.facing(),
            a.facingTarget(), Optional.ofNullable(a.tangentNormal()),
            Optional.ofNullable(a.facingNormal()), Optional.ofNullable(a.reversalAxis()));
        var avoidance = neighbors < 0 ? Optional.<NavigationSections.Avoidance>empty()
                                      : Optional.of(new NavigationSections.Avoidance(
                                            FRAME, new Avoidance(0, neighbors, 6)));
        return new NavigationSections.Following(
            Optional.ofNullable(value.strategy()), value.weights(), value.lookAheadDistance(),
            value.maximumPhaseCost(), limits.maximumLookAheadPhases(), limits.maximumModels(),
            limits.maximumFixedJunctions(), limits.maximumCandidates(), limits.maximumKeyBytes(),
            limits.maximumScratchBytes(), policyBytes, limits.maximumRecoveryPhases(),
            Optional.of(axes), avoidance);
    }
    static void sectionRequestProfile(GroundPlanner planner) {
        for (int scenario = 0; scenario < 3; ++scenario) {
            long policyBytes = scenario == 1 ? 0 : 65536;
            double responseTime = scenario == 2 ? 1 : 1.5;
            var request = GroundContract.request(12, 1024, 4_000_000, 3.25);
            var host = new Host(false, false, false);
            var options = options(host, 4096);
            var velocity = options.common().following().velocity();
            var settings = new Steering.Settings(
                velocity.maximumSpeed(), velocity.maximumAcceleration(), velocity.arrivalRadius(),
                velocity.slowingRadius(), velocity.fleeDistance(), null, null,
                OptionalDouble.empty(), new FacingSettings(responseTime, 1.5, 6));
            var steering = new NavigationSections.SteeringSettings(
                settings, velocity.maximumTerms(), velocity.maximumScratchBytes(),
                new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()),
                Optional.empty());
            var sections = NavigationSections.builder()
                               .steering(steering)
                               .following(requestFollowing(options, policyBytes, -1))
                               .build();
            try (var parent =
                     groundProfile(request, options, null, null, SectionRequestContract.ALL);
                 var child = parent.forRequest(SectionRequestContract.navigation(false), sections,
                                               SectionRequestContract.LIMITS)) {
                require(!child.sectionRequestReport().orElseThrow().following().sharedTable(),
                        "new following table is owned by request");
                parent.close();
                try (var plan = groundChain(planner, child, request)
                                    .openOriented(request.request(), new GroundContract.Host(.5),
                                                  AttemptLimits.from(request.limits()),
                                                  new Binding(FRAME, host, host::sample, 4096))) {
                    child.close();
                    var report = plan.report();
                    for (int i = 0; i < 1024 && report.status() == Status.PLANNING; ++i)
                        report = plan.advance(8);
                    require(report.status() == Status.READY, "oriented section guide");
                    if (policyBytes == 0) {
                        var admission = plan.follow(admission(plan.followingGuide().orElseThrow()));
                        require(admission.status() == Status.MEMORY_LIMIT &&
                                    !admission.committed() && host.observations == 0,
                                "request policy quota refuses before actuation");
                    } else if (scenario == 2) {
                        var execution =
                            prepare(plan, new Revision(203, 1)).execution().orElseThrow();
                        var current =
                            new ExecutionDriver(request.body(), request.world(), request.start());
                        var refused = execution.propose(current.current, .125);
                        require(refused.command().isEmpty() &&
                                    refused.report().movement() == Status.INVALID &&
                                    refused.report().authority() == Authority.FREE &&
                                    current.effects == 0,
                                "facing response must exceed half the candidate phase interval");
                    } else {
                        drive(prepare(plan, new Revision(203, 1)), host, request.body(),
                              request.world(), request.start(), request.goal());
                    }
                }
            }
        }
    }
    static void sectionRequestAvoidance(GroundPlanner ground, VolumePlanner volume) {
        sharedAvoidance(ground, volume, -1, true, 0);
        sharedAvoidance(ground, volume, -1, true, 3);
    }

    private static void resolvedGround(GroundPlanner planner) {
        var request = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var geometry = new GroundContract.Host(.5);
        var otherGeometry = new GroundContract.Host(.5);
        var first = new Host(false, false, false);
        var second = new Host(false, false, true);
        var caps = AttemptLimits.from(request.limits());
        try (var profile = groundProfile(request, options(first, 4096))) {
            var chain = groundChain(planner, profile, request);
            refusedOpen(() -> chain.open(request.request(), geometry, caps), Status.UNSUPPORTED);
            refusedOpen(() -> chain.openOriented(request.request(), geometry, caps,
                new Binding(new Revision(FRAME.identity(), FRAME.revision() + 1), first, first::sample, 4096)), Status.STALE);
            refusedOpen(() -> chain.openOriented(request.request(), geometry, caps,
                new Binding(FRAME, first, first::sample, 1)), Status.MEMORY_LIMIT);
            require(geometry.samples() == 0 && geometry.validations() == 0, "binding refusals precede geometry callbacks");
            try (var valid = chain.openOriented(request.request(), geometry, caps, new Binding(FRAME, first, first::sample, 4096));
                 var blocked = chain.openOriented(request.request(), otherGeometry, caps, new Binding(FRAME, second, second::sample, 4096))) {
                profile.close();
                drive(prepare(valid), first, request.body(), request.world(), request.start(), request.goal());
                require(second.observations == 0 && second.sweep == null, "first plan cannot call the second binding");
                drive(prepare(blocked), second, request.body(), request.world(), request.start(), request.goal());
            }
        }
    }

    private static void resolvedGroundSession(GroundPlanner planner) {
        var base = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var request = new GroundRequest(base.world(), base.request(), base.body(), base.mesh(), base.gravity(),
            base.start(), withPose(base.goal(), base.goal().hostState() + 1), base.moves(), base.settings(), base.limits());
        var geometry = new GroundContract.Host(.5);
        var live = new Host(false, false, false);
        var snapshot = new SnapshotPose();
        try (var profile = groundProfile(request, options(live, 4096), REPAIR);
             var session = groundChain(planner, profile, request).openSession(request.request(),
                 new SessionRevisions(SOURCE, GRAPH), geometry, geometry::validate, AttemptLimits.from(request.limits()),
                 new SessionBinding(new Binding(FRAME, live, live::sample, 4096), snapshot::sample))) {
            profile.close();
            var before = ready(session);
            var ids = new long[Math.toIntExact(session.canonicalRange().orElseThrow().states())];
            for (int index = 0; index < ids.length; index++) {
                ids[index] = index;
            }
            var after = repairedSnapshot(session, geometry::validate, snapshot, before, ids, false);
            drive(session.follow(admission(session.followingGuide().orElseThrow())),
                live, request.body(), after.liveWorld(), request.start(), request.goal(), false);
        }
    }

    private static NavigationProfile.Builder volumeProfile(VolumeRequest request, Host host) {
        var caps = request.limits();
        var prep = caps.preparation();
        var motion = request.moves().getFirst();
        return profile(options(host, 4096), request.settings().strategy(), request.settings().execution(),
            new NavigationProfile.Limits(caps.searchStates(), caps.queueEntries(), caps.searchBytes(), caps.pathBytes(),
                prep.checkBytes(), prep.sequencePhases(), prep.sequenceScratchBytes(), prep.sequenceBytes(), prep.samplingBytes()),
            motion.movement(), OptionalDouble.of(motion.maximumControlAcceleration()));
    }

    private static VolumeRequest.AttemptLimits volumeLimits(VolumeRequest request) {
        var caps = request.limits();
        var prep = caps.preparation();
        return new VolumeRequest.AttemptLimits(prep.work(), prep.inputBytes(), caps.volumeTemporaryBytes(),
            caps.volumeRetainedBytes(), caps.volumeCells(), caps.sourceBytes(), caps.sourceScratchBytes(), caps.proposalsPerState());
    }

    private static void resolvedVolumeSession() {
        var goal = VolumeContract.GOAL;
        var request = VolumeContract.fixture(1024, 1 << 20, withPose(goal, goal.hostState() + 1));
        var geometry = new VolumeContract.Host();
        var live = new Host(true, false, false);
        var snapshot = new SnapshotPose();
        try (var profile = volumeProfile(request, live).repair(REPAIR)
                .resolve(new Revision(199, 1), new Revision(200, 1),
                    new NavigationProfile.SetupLimits(4096, 4096, 1, 32, 8192, 8192));
             var session = new VolumeNavigation().agent(request.body()).usingProfile(profile)
                .in(new VolumeNavigation.World(request.world(), request.domain(), request.gravity()))
                .variants(request.variants()).from(request.start()).goal(request.goal())
                .openSession(request.request(), new SessionRevisions(SOURCE, GRAPH), geometry, geometry::validate,
                    volumeLimits(request), new SessionBinding(new Binding(FRAME, live, live::sample, 4096), snapshot::sample))) {
            profile.close();
            // The free root has two anchor IDs and one canonical variant.
            var after = repairedSnapshot(session, geometry::validate, snapshot, ready(session),
                                         new long[] {0, 1, 2}, false);
            drive(session.follow(admission(session.followingGuide().orElseThrow())),
                live, request.body(), after.liveWorld(), request.start(), request.goal(), false);
        }
    }

    private static NavigationSession.Report ready(NavigationSession session) {
        var report = session.report();
        for (int slice = 0; slice < 1024 && report.plan().status() == Status.PLANNING; ++slice) {
            report = session.advance(8);
        }
        require(report.plan().status() == Status.READY, "snapshot-oriented route " + report);
        return report;
    }

    private static Options sessionOptions(Host live, SnapshotPose initial) {
        var base = options(live, 4096);
        return new Options(base.common(), base.axes(), base.frame(), live,
                           (request, time, available) -> {
                               ++initial.samples;
                               return live.sample(request, time, available);
                           });
    }

    private static void standaloneGroundRepair(GroundPlanner planner) {
        var base = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var goal = withPose(base.goal(), base.goal().hostState() + 1);
        var request = new GroundRequest(base.world(), base.request(), base.body(), base.mesh(),
                                        base.gravity(), base.start(), goal, base.moves(),
                                        base.settings(), base.limits());
        var geometry = new GroundContract.Host(.5);
        var live = new Host(false, false, false);
        var initial = new SnapshotPose();
        var input = new GroundSession.Input(request, SOURCE, GRAPH, 1 << 20, 512);
        try (var session = planner.openSessionWithOrientedFollowing(
                 input, IncrementalStrategy.LPA_STAR, geometry, geometry::validate,
                 sessionOptions(live, initial))) {
            var before = ready(session);
            var ids = new long[Math.toIntExact(session.canonicalRange().orElseThrow().states())];
            for (int index = 0; index < ids.length; ++index)
                ids[index] = index;
            var after = repairedSnapshot(session, geometry::validate, initial, before, ids, true);
            int initialCalls = initial.samples;
            drive(session.follow(admission(session.followingGuide().orElseThrow())), live,
                  request.body(), after.liveWorld(), request.start(), goal, false);
            require(initial.samples > initialCalls,
                    "Ground execution still uses its live pose sampler");
        }
    }

    private static void standaloneVolumeRepair(VolumePlanner planner) {
        var goal = withPose(VolumeContract.GOAL, VolumeContract.GOAL.hostState() + 1);
        var request = VolumeContract.fixture(1024, 1 << 20, goal);
        var geometry = new VolumeContract.Host();
        var live = new Host(true, false, false);
        var initial = new SnapshotPose();
        var input = new VolumePlanner.SessionInput(request, SOURCE, GRAPH, 1 << 20, 3);
        try (var session = planner.openSessionWithOrientedFollowing(
                 input, IncrementalStrategy.LPA_STAR, geometry, geometry::validate,
                 sessionOptions(live, initial))) {
            var after = repairedSnapshot(session, geometry::validate, initial, ready(session),
                                         new long[] {0, 1, 2}, true);
            int initialCalls = initial.samples;
            drive(session.follow(admission(session.followingGuide().orElseThrow())), live,
                  request.body(), after.liveWorld(), request.start(), goal, false);
            require(initial.samples > initialCalls,
                    "Volume execution still uses its live pose sampler");
        }
    }

    private static NavigationSession.Report
    repairedSnapshot(NavigationSession session, MovementValidator validator, SnapshotPose oldPose,
                     NavigationSession.Report before, long[] ids, boolean initialPoseAlsoLive) {
        require(oldPose.samples > 0, "initial planning must use the snapshot pose");
        var world = new Revision(before.snapshotWorld().identity(), before.snapshotWorld().revision() + 1);
        var request = new Revision(before.request().identity(), before.request().revision() + 1);
        var graph = new Revision(before.graph().identity(), before.graph().revision() + 1);
        var change = new Change(SOURCE, GRAPH, graph, request, world, 4_000_000, 1 << 20);
        var missing = session.repair(change, ids, validator);
        require(missing.status() == Status.UNSUPPORTED && !missing.committed() && session.report().equals(before),
            "oriented repair requires a pose for its snapshot");
        var replacement = new SnapshotPose();
        var noWork = new Change(SOURCE, GRAPH, graph, request, world, 0, change.inputBytes());
        var limited = session.repair(noWork, ids, validator, replacement::sample);
        require(limited.status() == Status.WORK_LIMIT && !limited.committed() && session.report().equals(before)
            && replacement.samples == 0, "repair work limit retains the old snapshot");
        var oldCalls = oldPose.samples;
        var repair = session.repair(change, ids, validator, replacement::sample);
        require(repair.committed() && repair.session().snapshotWorld().equals(world) &&
                    repair.session().liveWorld().equals(before.liveWorld()) &&
                    oldPose.samples == oldCalls,
                "repair only adopts the snapshot " + repair);
        require(session.publishWorld(world) == Status.READY, "publish the observed live epoch before advancing");
        var after = ready(session);
        require(
            after.snapshotWorld().equals(world) && after.liveWorld().equals(world) &&
                after.graph().equals(graph) && after.episode() == before.episode() + 1 &&
                replacement.samples > 0 &&
                (initialPoseAlsoLive ? oldPose.samples > oldCalls : oldPose.samples == oldCalls),
            "new planning epoch replaces only the snapshot callbacks " + after);
        return after;
    }

    private static final class SnapshotPose {
        private int samples;

        PoseSample sample(PoseRequest request, double time, long available) {
            ++samples;
            return new PoseSample(Status.READY,
                poseAt(request.initial(), request.terminal(), request.duration(), time), 1);
        }
    }

    private static void refusedOpen(Supplier<NavigationPlan> open, Status status) {
        try (var unexpected = open.get()) {
            throw new AssertionError("Unexpected oriented plan " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == status, "Expected " + status + ", got " + error.report());
        }
    }

    private static Admission prepare(NavigationPlan plan) { return prepare(plan, new Revision(199, 1)); }

    private static Admission prepare(NavigationPlan plan, Revision configuration) {
        return prepare(plan, configuration, null);
    }

    private static Admission prepare(NavigationPlan plan, Revision configuration, Revision expectedModel) {
        var report = plan.report();
        for (int slice = 0; slice < 1024 && report.status() == Status.PLANNING; ++slice) {
            report = plan.advance(8);
        }
        require(report.status() == Status.READY && report.phases() >= 2, "profile-oriented guide " + report);
        if (expectedModel != null)
            require(plan.phase(0).orElseThrow().model().equals(expectedModel) &&
                        plan.phase(0).orElseThrow().cost() == 0,
                    "oriented request preserves the changed model");
        var admitted = plan.follow(admission(plan.followingGuide().orElseThrow()));
        require(admitted.policy().orElseThrow().configuration().equals(configuration),
                "admission retains the resolved profile revision");
        return admitted;
    }

    private static void resolvedVolume() {
        var request = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var geometry = new VolumeContract.Host();
        geometry.solid = true;
        var host = new Host(true, false, false);
        try (var profile = volumeProfile(request, host)
                .resolve(new Revision(199, 1), new Revision(200, 1), new NavigationProfile.SetupLimits(4096, 4096, 1, 32, 8192, 8192));
             var plan = new VolumeNavigation().agent(request.body()).usingProfile(profile)
                .in(new VolumeNavigation.World(request.world(), request.domain(), request.gravity()))
                .variants(request.variants()).from(request.start()).goal(request.goal())
                .openOriented(request.request(), geometry,
                    volumeLimits(request),
                    new Binding(FRAME, host, host::sample, 4096))) {
            profile.close();
            drive(prepare(plan), host, request.body(), request.world(), request.start(), request.goal());
        }
    }

    private static Options options(Host host, long bytes) {
        var settings = new Settings(host.adaptive ? "rgn.seek" : null, host.adaptive ? 1 : 0, 64,
            host.adaptive ? List.of(1.0, .5, 0.0) : List.of(),
            new VelocityLimits(host.adaptive ? 2 : 3, 8, 0, 1, OptionalDouble.empty(), host.adaptive ? 2 : 1, 0),
            new Limits(host.adaptive ? 2 : 0, 4, 8, 3, 32, 65_536, 0, 65_536, 65_536, bytes));
        var axes = new Axes(null, null, host.predict ? "rgn.look-ahead" : "rgn.face-target",
            host.predict ? FacingTarget.TRANSLATION : FacingTarget.INDEPENDENT,
            null, UP, null, host.predict ? new PredictionSettings(4, OptionalDouble.empty()) : null,
            null, OptionalDouble.empty(), new FacingSettings(2, 3, 12));
        return new Options(new NavigationOptions(null, settings), axes, FRAME, host, host::sample,
            host.adaptive ? new Avoidance(0, 8, 6) : null);
    }

    static Policy fixedPosePolicy() {
        var options = options(new Host(false, false, false), 4096);
        return new Policy(options.common().following(), options.axes(), options.frame(), options.avoidance());
    }

    static Binding fixedPoseBinding(OrientedFollowing.PoseSampler pose) {
        return new Binding(FRAME, new Host(false, false, false), pose, 4096);
    }

    static Request admission(Guide guide) {
        return new Request(new Permissions(guide, new Revision(193, 1), List.of(0L), List.of()),
            new Revision(194, 1), EXECUTION, 4096, 4096, 65_536);
    }

    private static void ground(GroundPlanner planner, boolean stale, boolean collision) {
        var request = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var geometry = new GroundContract.Host(.5);
        var host = new Host(false, stale, collision);
        var selected = options(host, 4096);
        if (!stale && !collision) {
            // The independent-facing fixture has one normal and one ASCII key.
            long exact = NativeContext.linearFollowingInputBytes() +
                         NativeContext.orientedFollowingInputBytes() + 3 * Double.BYTES +
                         selected.axes().facing().length();
            var insufficient = options(host, exact - 1);
            refusedOpen(()
                            -> planner.openWithOrientedFollowing(
                                request, geometry,
                                (body, anchor, available)
                                    -> {
                                    throw new AssertionError(
                                        "Oriented input refusal must precede anchor callbacks");
                                },
                                insufficient),
                        Status.MEMORY_LIMIT);
            require(geometry.samples() == 0, "oriented input refusal before source sampling");
            selected = options(host, exact);
        }
        try (var plan = planner.openWithOrientedFollowing(request, geometry, selected)) {
            var report = plan.report();
            for (int slice = 0; slice < 1024 && report.status() == Status.PLANNING; ++slice) {
                report = plan.advance(8);
            }
            require(report.status() == Status.READY && report.phases() >= 2, "Ground guide " + report);
            var guide = plan.followingGuide().orElseThrow();
            var admitted = plan.follow(admission(guide));
            drive(admitted, host, request.body(), request.world(), request.start(), request.goal());
        }
    }

    private static void standaloneVolume(VolumePlanner planner) {
        var request = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var geometry = new VolumeContract.Host();
        geometry.solid = true;
        var host = new Host(true, false, false);
        try (var plan = planner.openWithOrientedFollowing(request, geometry, options(host, 4096))) {
            var report = plan.report();
            for (int slice = 0; slice < 1024 && report.status() == Status.PLANNING; ++slice)
                report = plan.advance(8);
            require(report.status() == Status.READY && report.phases() >= 2,
                    "Direct Volume oriented guide " + report);
            drive(plan.follow(admission(plan.followingGuide().orElseThrow())), host, request.body(),
                  request.world(), request.start(), request.goal());
        }
    }

    private static void volume(VolumePlanner planner) {
        var request = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var geometry = new VolumeContract.Host();
        geometry.solid = true;
        var host = new Host(true, false, false);
        var input = new VolumePlanner.SessionInput(request, new Revision(195, 1), new Revision(196, 1), 1 << 20, 512);
        try (var session = planner.openSessionWithOrientedFollowing(input, IncrementalStrategy.LPA_STAR,
                geometry, geometry::validate, options(host, 4096))) {
            var report = session.report();
            for (int slice = 0; slice < 1024 && report.plan().status() == Status.PLANNING; ++slice) {
                report = session.advance(8);
            }
            require(report.plan().status() == Status.READY && report.plan().phases() >= 2, "Volume guide " + report);
            var guide = session.followingGuide().orElseThrow();
            drive(session.follow(admission(guide)), host, request.body(), request.world(), request.start(), request.goal());
        }
    }

    private static void sharedAvoidance(GroundPlanner ground, VolumePlanner volume, int coordinatedIndex) {
        sharedAvoidance(ground, volume, coordinatedIndex, false);
    }

    private static void sharedAvoidance(GroundPlanner ground, VolumePlanner volume, int coordinatedIndex,
                                        boolean resolved) {
        sharedAvoidance(ground, volume, coordinatedIndex, resolved, -1);
    }
    private static void sharedAvoidance(GroundPlanner ground, VolumePlanner volume,
                                        int coordinatedIndex, boolean resolved,
                                        int requestNeighbors) {
        var base = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var request = new GroundRequest(base.world(), base.request(), 43, base.mesh(), base.gravity(),
            base.start(), base.goal(), base.moves(), base.settings(), base.limits());
        var groundGeometry = new GroundContract.Host(.5, request.body());
        var volumeRequest = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var volumeGeometry = new VolumeContract.Host();
        volumeGeometry.solid = true;
        var groundHost = new Host(groundGeometry::validate);
        var volumeHost = new Host(volumeGeometry::validate);
        var setup = new VolumePlanner.SessionInput(volumeRequest, new Revision(197, 1),
            new Revision(198, 1), 1 << 20, 512);
        var groundDriver = new ExecutionDriver(request.body(), request.world(), request.start());
        var volumeDriver = new ExecutionDriver(volumeRequest.body(), volumeRequest.world(), volumeRequest.start());
        try (var plan = resolved ? openAvoidingProfile(ground, request, groundGeometry, groundHost,
                                                       requestNeighbors)
                                 : ground.openWithOrientedFollowing(request, groundGeometry,
                                                                    options(groundHost, 4096));
             var session = volume.openSessionWithOrientedFollowing(
                 setup, IncrementalStrategy.LPA_STAR, volumeGeometry,
                 volumeGeometry::validate, options(volumeHost, 4096))) {
            var groundReport = plan.report();
            var volumeReport = session.report();
            for (int slice = 0; slice < 1024 && groundReport.status() == Status.PLANNING; ++slice) {
                groundReport = plan.advance(8);
            }
            for (int slice = 0; slice < 1024 && volumeReport.plan().status() == Status.PLANNING; ++slice) {
                volumeReport = session.advance(8);
            }
            require(groundReport.status() == Status.READY && volumeReport.plan().status() == Status.READY,
                "Ground and Volume guides ready");
            var groundExecution = plan.follow(admission(plan.followingGuide().orElseThrow())).execution().orElseThrow();
            var volumeGuide = session.followingGuide().orElseThrow();
            var v = admission(volumeGuide);
            var volumeAdmission = session.follow(new Request(v.permissions(), v.policy(), new Revision(192, 2),
                v.maximumPermissionBytes(), v.maximumWireBytes(), v.work()));
            var volumeExecution = volumeAdmission.execution().orElseThrow();

            var self = groundDriver.current;
            var flying = volumeDriver.current;
            var peer = independent(self, new Vec3(5, .5, -4.5));
            var actors = List.of(actor(self), actor(flying), peer);
            var coverage = new Bounds(new Vec3(-32, -32, -32), new Vec3(64, 64, 64));
            var snapshot = new AvoidanceSnapshot.Metadata(self.source(), new Revision(199, 1), FRAME, coverage, 0, 0);
            var separation = new Separation(2, 2, .5, .01);
            var projection = new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 1e-8, 1e-8, 1e-9);
            if (coordinatedIndex >= 0) {
                var groundActor = new ActorExecution(groundExecution, groundDriver, 0,
                    new MovementExecution.AvoidancePlane(UP, 0, 0), groundGeometry::validate);
                var volumeActor = new ActorExecution(volumeExecution, volumeDriver, 1, null, volumeGeometry::validate);
                coordinate(coordinatedIndex == 1 ? volumeActor : groundActor,
                    coordinatedIndex == 1 ? groundActor : volumeActor, snapshot, actors, separation, projection,
                    coordinatedIndex == 2);
                require(groundHost.interior && volumeHost.interior, "coordinated phases keep whole-body validation");
                return;
            }
            var limited = AvoidanceSnapshot.build(snapshot, actors, separation, projection,
                new AvoidanceSnapshot.Limits(1000, 1, 8, 2, 4096));
            require(limited.status() == Status.MEMORY_LIMIT && limited.snapshot().isEmpty(), "native memory cap");
            var noWork = AvoidanceSnapshot.build(snapshot, actors, separation, projection,
                new AvoidanceSnapshot.Limits(0, 65_536, 8, 2, 4096));
            require(noWork.status() == Status.WORK_LIMIT && noWork.snapshot().isEmpty(), "conversion work cap");
            var built = AvoidanceSnapshot.build(snapshot, actors, separation, projection,
                new AvoidanceSnapshot.Limits(1000, 65_536, 8, 2, 4096));
            require(built.status() == Status.READY && built.work() > actors.size()
                && built.residentBytes() > 0 && built.residentBytes() <= built.peakBytes()
                && built.peakBytes() <= 65_536, "shared index quota " + built);
            var population = built.snapshot().orElseThrow();
            try (population) {
                var g = groundExecution.proposeAvoiding(self, .125, population, 0, true,
                    new MovementExecution.AvoidancePlane(UP, 0, 0));
                if (requestNeighbors == 0) {
                    require(g.command().isEmpty() && g.report().movement() == Status.MEMORY_LIMIT &&
                                g.report().authority() == Authority.FREE &&
                                groundDriver.effects == 0,
                            "zero request neighbor quota refuses before effect: " + g);
                    return;
                }
                var f = volumeExecution.proposeAvoiding(flying, .125, population, 1, true);
                require(g.command().isPresent() && f.command().isPresent(),
                    "two proposals borrowing one snapshot " + g + " " + f);
                require(!g.command().orElseThrow().execution().equals(f.command().orElseThrow().execution()),
                    "independent authorities");
                settle(groundExecution, groundDriver, g);
                settle(volumeExecution, volumeDriver, f);
            }
            try {
                groundExecution.proposeAvoiding(groundDriver.current, .125, population, 0, true);
                throw new AssertionError("closed snapshot was accepted");
            } catch (IllegalStateException expected) {
                require(expected.getMessage().contains("closed"), "closed snapshot reports its lifetime");
            }
            stopAtJunction(groundExecution, groundDriver, separation, projection, coverage, Status.STALE);
            stopAtJunction(volumeExecution, volumeDriver, separation, projection, coverage, Status.UNSUPPORTED);
            require(groundHost.interior && volumeHost.interior && groundHost.turns > 0 && volumeHost.turns > 0,
                "both physical validators saw an oriented phase");
        }
    }

    private static NavigationPlan openAvoidingProfile(GroundPlanner planner, GroundRequest request,
                                            GroundHost geometry, Host host, int requestNeighbors) {
        var options = options(host, 4096);
        if (requestNeighbors < 0) {
            try (var profile = groundProfile(request, options)) {
                return groundChain(planner, profile, request)
                    .openOriented(request.request(), geometry, AttemptLimits.from(request.limits()),
                                  new Binding(FRAME, host, host::sample, 4096));
            }
        }
        var sections = NavigationSections.builder()
                           .following(requestFollowing(options, 65536, requestNeighbors))
                           .build();
        try (var parent = groundProfile(request, options, null, null, SectionRequestContract.ALL);
             var child = parent.forRequest(SectionRequestContract.navigation(false), sections,
                                           SectionRequestContract.LIMITS)) {
            require(child.sectionRequestReport()
                            .orElseThrow()
                            .configuration()
                            .orElseThrow()
                            .following()
                            .orElseThrow()
                            .avoidance()
                            .orElseThrow()
                            .settings()
                            .maximumNeighbors() == requestNeighbors,
                    "native following avoidance snapshot");
            return groundChain(planner, child, request)
                .openOriented(request.request(), geometry, AttemptLimits.from(request.limits()),
                              new Binding(FRAME, host, host::sample, 4096));
        }
    }

    private record ActorExecution(MovementExecution execution, ExecutionDriver driver, int index,
                                  MovementExecution.AvoidancePlane plane, MovementValidator physics) {
        Proposal independent(AvoidanceSnapshot population) {
            return execution.proposeAvoiding(driver.current, .125, population, index, true, plane);
        }
    }

    private static void coordinate(ActorExecution dependent, ActorExecution peer, AvoidanceSnapshot.Metadata snapshot,
                                   List<Actor> actors, Separation separation, AvoidanceSnapshot.Projection projection,
                                   boolean earlyStop) {
        var budget = new AvoidanceSnapshot.Limits(1000, 65_536, 8, 2, 4096);
        try (var initial = AvoidanceSnapshot.build(snapshot, actors, separation, projection, budget)
                .snapshot().orElseThrow()) {
            var proposed = peer.independent(initial);
            require(proposed.command().orElseThrow().coordination().isEmpty(), "independent peer begins without a permit");
            settle(peer.execution(), peer.driver(), proposed);
        }
        var applied = peer.driver().current;
        var self = dependent.driver().current;
        var current = new AvoidanceSnapshot.Metadata(snapshot.world(), new Revision(snapshot.population().identity(), 2),
            snapshot.frame(), snapshot.coverage(), snapshot.sampledAt(), snapshot.validUntil());
        var liveActors = new ArrayList<>(actors);
        liveActors.set(peer.index(), actor(applied));
        var accepted = new Peer(peer.execution(), applied.owner().orElseThrow(), peer.index(), applied.body(), applied.version(), 1, 0);
        var permitId = new Revision(211 + dependent.index() + (earlyStop ? 2 : 0), 2);
        if (!earlyStop && dependent.index() == 0) {
            try (var unexpected = PermitProtection.open(permitId.identity(), 0)) {
                throw new AssertionError(unexpected.read());
            } catch (ExecutionException expected) {
                require(expected.status() == Status.MEMORY_LIMIT, "fixed protection cap");
            }
        }
        try (var protection = PermitProtection.open(permitId.identity(), 4096)) {
            var offered = permit(self, permitId, current.population(), accepted, new PhaseCoordination.Limits(1, 4096, 4096));
            protectBegin(dependent, peer, current, liveActors, separation, projection, offered, protection);
            driveProtected(dependent, peer, current, liveActors, earlyStop, permitId, protection);
        }
    }

    private static void protectBegin(ActorExecution dependent, ActorExecution peer, AvoidanceSnapshot.Metadata current,
                                     List<Actor> liveActors, Separation separation, AvoidanceSnapshot.Projection projection,
                                     Permit offered, PermitProtection protection) {
        var limits = offered.limits();
        var permitId = offered.revision();
        var accepted = offered.peers().getFirst();
        var self = dependent.driver().current;
        var applied = peer.driver().current;
        var budget = new AvoidanceSnapshot.Limits(1000, 65_536, 8, 2, 4096);
        var unused = new Revision(permitId.identity(), 1);
        var first = permit(self, unused, current.population(), accepted, limits);
        require(protection.offer(first, self).state() == PermitProtection.State.OFFERED, "offer without protection");
        expectCloseRefusal(protection, Status.REFUSED);
        require(protection.revoke(unused).state() == PermitProtection.State.IDLE
            && protection.offer(first, self).status() == Status.STALE, "revoked offer cannot be reused");
        var wrongVersion = new Observation(self.body(), self.source(), self.version() + 1, self.time(),
            self.state(), self.owner());
        require(protection.offer(offered, wrongVersion).status() == Status.INVALID, "offer observes exact version");
        require(protection.offer(offered, self).state() == PermitProtection.State.OFFERED, "offer next revision");
        try (var population = AvoidanceSnapshot.build(current, liveActors, separation, projection, budget)
                .snapshot().orElseThrow()) {
            var olderPopulation = new Revision(current.population().identity(), 1);
            expectPermitRefusal(dependent, population, permit(self, permitId, olderPopulation, accepted, limits),
                Status.STALE);
            var wrongReceipt = new Peer(peer.execution(), applied.owner().orElseThrow(), peer.index(), applied.body(), applied.version(), 2, 0);
            expectPermitRefusal(dependent, population, permit(self, permitId, current.population(), wrongReceipt, limits),
                Status.STALE);
            var staleObservation = new Peer(peer.execution(), applied.owner().orElseThrow(), peer.index(), applied.body(),
                applied.version() - 1, 1, 0);
            expectPermitRefusal(dependent, population,
                permit(self, permitId, current.population(), staleObservation, limits), Status.STALE);
            var wrongBody = new Peer(peer.execution(), applied.owner().orElseThrow(), peer.index(), self.body(), applied.version(), 1, 0);
            expectPermitRefusal(dependent, population, permit(self, permitId, current.population(), wrongBody, limits),
                Status.STALE);
            var duplicate = new Permit(permitId, current.population(), FRAME, self.body(), self.version(),
                self.time(), 2, List.of(accepted, accepted), new PhaseCoordination.Limits(2, 4096, 4096));
            expectPermitRefusal(dependent, population, duplicate, Status.INVALID);
            expectPermitRefusal(dependent, population, permit(self, permitId, current.population(), accepted,
                new PhaseCoordination.Limits(1, 0, 4096)), Status.MEMORY_LIMIT);
            expectPermitRefusal(dependent, population, permit(self, permitId, current.population(), accepted,
                new PhaseCoordination.Limits(0, 4096, 4096)), Status.WORK_LIMIT);
            require(dependent.driver().effects == 0, "refused permits have no physical effect");
            var coordinated = dependent.execution().proposeCoordinated(self, .125, population, dependent.index(),
                true, dependent.plane(), permit(self, permitId, current.population(), accepted, limits));
            require(coordinated.conversionWork() == 1 && coordinated.conversionPeakBytes() > 0
                && coordinated.conversionPeakBytes() <= 4096, "bounded transport of applied peer evidence");
            var begin = coordinated.proposal().command().orElseThrow(
                () -> new AssertionError(coordinated.proposal().toString()));
            require(begin.coordination().equals(Optional.of(permitId)) && begin.regionalRevision().isEmpty()
                && begin.regionalContinuation().isEmpty(), "permit remains distinct from regional proofs");
            require(peer.driver().current.equals(applied) && begin.before().equals(self),
                "host compares both observations before applying the permitted effect");
            var keyMismatch = new Command(begin.execution(), begin.sequence() + 1, begin.kind(), begin.before(),
                begin.phase(), begin.begin(), begin.end(), begin.phaseFinal(), begin.releasesAtPhaseEnd(),
                begin.regionalRevision(), begin.regionalContinuation(), begin.coordination());
            require(protection.commit(dependent.execution(), keyMismatch, self, 1).status() == Status.STALE,
                "wrong pending sequence");
            var wrongActor = new Observation(self.body() + 1, self.source(), self.version(), self.time(),
                self.state(), self.owner());
            require(protection.commit(dependent.execution(), begin, wrongActor, 1).status() == Status.STALE,
                "wrong body at host commit");
            require(protection.commit(dependent.execution(), begin, self, 0).status() == Status.WORK_LIMIT,
                "first effect uses an explicit grant");
            var committed = protection.commit(dependent.execution(), begin, self, 1);
            require(committed.status() == Status.READY && committed.state() == PermitProtection.State.COMMITTED
                && committed.work() == 1 && committed.protectedUntil().orElseThrow() == self.time() + begin.phase().duration(),
                "physical transaction protects the peer before applying");
            var appliedBegin = dependent.driver().apply(begin, null);
            var unresolved = dependent.execution().acknowledge(echo(appliedBegin, Optional.empty()));
            require(unresolved.pendingSequence() == begin.sequence() && unresolved.authority() == Authority.UNKNOWN,
                "a missing echo leaves the applied effect in reconciliation");
            unresolved = dependent.execution().acknowledge(echo(appliedBegin, Optional.of(unused)));
            require(unresolved.pendingSequence() == begin.sequence() && unresolved.authority() == Authority.UNKNOWN,
                "an incorrect echo leaves the same effect in reconciliation");
            require(dependent.execution().propose(dependent.driver().current, .125).command().isEmpty(),
                "reconciliation cannot issue a second command");
            var began = dependent.execution().acknowledge(echo(appliedBegin, begin.coordination()));
            require(began.authority() == Authority.OWNED && began.pendingSequence() == 0
                && dependent.driver().effects == 1, "the matching echo settles the single applied effect");
        }

    }

    private static void driveProtected(ActorExecution dependent, ActorExecution peer, AvoidanceSnapshot.Metadata current,
                                       List<Actor> liveActors, boolean earlyStop, Revision permitId,
                                       PermitProtection protection) {
        var retiring = protection.revoke(permitId);
        require(retiring.state() == PermitProtection.State.RETIRING && retiring.protectedUntil().isPresent(),
            "retiring still protects the applied pair");
        expectCloseRefusal(protection, Status.AUTHORITY_UNRESOLVED);
        for (int step = 0; step < 128; ++step) {
            var proposal = dependent.execution().propose(dependent.driver().current, .125);
            var command = proposal.command().orElseThrow(() -> new AssertionError(proposal.toString()));
            require(command.coordination().equals(Optional.of(permitId)), "the same permit stamps advances");
            var peerStep = peer.execution().propose(peer.driver().current, .125);
            var peerCommand = peerStep.command().orElseThrow();
            require(peerCommand.kind() == CommandKind.ADVANCE && peerCommand.before().time() == command.before().time()
                && peerCommand.phaseFinal() == command.phaseFinal(), "the host preserves the applied peer program");
            settle(peer.execution(), peer.driver(), peerStep);
            var appliedAdvance = apply(dependent.execution(), dependent.driver(), command);
            var endpoint = appliedAdvance.observation().orElseThrow();
            if (step == 0) {
                var deadline = new Observation(endpoint.body(), endpoint.source(), endpoint.version(),
                    retiring.protectedUntil().orElseThrow(), command.phase().terminal(), endpoint.owner());
                require(protection.complete(dependent.execution(), command, deadline, 1e-6, 1e-6)
                    .state() == PermitProtection.State.RETIRING, "time alone cannot release a nonfinal effect");
            }
            if (command.phaseFinal()) {
                var complete = protection.complete(dependent.execution(), command, endpoint, 1e-6, 1e-6);
                require(complete.status() == Status.READY && complete.state() == PermitProtection.State.IDLE
                    && complete.protectedUntil().isEmpty(), "observed endpoint releases the protected peer");
            }
            dependent.execution().acknowledge(echo(appliedAdvance, command.coordination()));
            if (earlyStop) {
                verifyAndStop(dependent, peer, current, liveActors, protection, command, peerCommand);
                return;
            }
            if (command.phaseFinal()) {
                stop(dependent);
                stop(peer);
                return;
            }
        }
        throw new AssertionError("Coordinated phase did not reach its physical boundary");
    }

    private static void expectCloseRefusal(PermitProtection protection, Status expected) {
        try {
            protection.close();
            throw new AssertionError("closed an outstanding registration");
        } catch (ExecutionException error) {
            require(error.status() == expected, "protection close status " + error.status());
        }
    }

    private static void verifyAndStop(ActorExecution dependent, ActorExecution peer, AvoidanceSnapshot.Metadata original,
                                      List<Actor> actors, PermitProtection protection, Command phase, Command peerPhase) {
        var self = dependent.driver().current;
        var other = peer.driver().current;
        var sample = new AvoidanceSnapshot.Metadata(original.world(), new Revision(original.population().identity(), 3),
            FRAME, original.coverage(), self.time(), self.time());
        var mob = actors.get(2).observation().state().position();
        var live = new ArrayList<>(actors);
        live.set(dependent.index(), actor(self));
        live.set(peer.index(), actor(other));
        live.set(2, independent(self, mob));
        var first = new ExecutionDriver.Braking(self.state());
        var second = new ExecutionDriver.Braking(other.state());
        double horizon = Math.max(first.duration(), second.duration());
        require(horizon > 0 && self.time() + horizon < protection.read().protectedUntil().orElseThrow(),
            "host stops before the protected deadline");
        verifyBrake(sample, live, dependent, phase, first, horizon);
        verifyBrake(sample, live, peer, peerPhase, second, horizon);

        dependent.execution().requestInterruption();
        peer.execution().requestInterruption();
        var stop = dependent.execution().propose(self, .125).command().orElseThrow();
        var peerStop = peer.execution().propose(other, .125).command().orElseThrow();
        require(stop.kind() == CommandKind.INTERRUPT && peerStop.kind() == CommandKind.INTERRUPT,
            "publish the jointly validated fallback");
        var uncertain = new Receipt(stop.execution(), stop.sequence(), Disposition.UNKNOWN,
            MovementExecution.Issue.NONE, Status.READY, Optional.empty());
        require(protection.completeVerifiedStop(dependent.execution(), uncertain).state()
            == PermitProtection.State.RETIRING, "unknown stop cannot release the pair");
        var observedPeer = peer.driver().apply(peerStop, null);
        var observedSelf = dependent.driver().apply(stop, null);
        require(observedPeer.observation().orElseThrow().state().equals(second.terminal())
            && observedSelf.observation().orElseThrow().state().equals(first.terminal()), "host applies the proved brakes");
        require(protection.completeVerifiedStop(dependent.execution(), echo(observedSelf, Optional.empty())).status()
            == Status.REFUSED,
            "the exact stop must echo the protected permit");
        var confirmed = echo(observedSelf, phase.coordination());
        var inconsistent = new Receipt(confirmed.execution(), confirmed.sequence(), confirmed.disposition(),
            confirmed.issue(), Status.REFUSED, confirmed.observation(), confirmed.regionalRevision(),
            confirmed.regionalContinuation(), confirmed.coordination(), confirmed.steeringBoundary());
        require(protection.completeVerifiedStop(dependent.execution(), inconsistent).status() == Status.REFUSED,
            "a receipt rejected by execution cannot release protection");
        var complete = protection.completeVerifiedStop(dependent.execution(), confirmed);
        require(complete.status() == Status.READY && complete.state() == PermitProtection.State.IDLE,
            "verified fallback releases protection");
        require(dependent.execution().acknowledge(confirmed).authority() == Authority.FREE
            && peer.execution().acknowledge(observedPeer).authority() == Authority.FREE,
            "both physical stop receipts release their authorities");
    }

    private static void verifyBrake(AvoidanceSnapshot.Metadata snapshot, List<Actor> actors, ActorExecution actor,
                                    Command command, ExecutionDriver.Braking brake, double horizon) {
        var before = actor.driver().current;
        var phase = new MovementPhase(before.state(), brake.terminal(), command.phase().model(),
            horizon, 0, command.phase().contact());
        require(actor.physics().validate(before.body(), phase, brake.bounds(0, horizon), 4096).status() == Status.READY,
            "host validates geometry and contacts for the brake");
        var trace = new AvoidanceTrace.Trace(before, FRAME, brake.terminal(), actor.index(), horizon, 0,
            (begin, end, available) -> new SeparationProof.BoundsResult(Status.READY, brake.bounds(begin, end), 1));
        var proof = AvoidanceTrace.verify(snapshot, actors, trace, new Separation(horizon, 2, .5, .01),
            new SeparationProof.Limits(4096, 65_536, 8, 2, 2, 8, 6));
        require(proof.status() == Status.READY, "continuous separation for each conservative braking trace " + proof);
    }

    private static Permit permit(Observation self, Revision id, Revision population, Peer peer,
                                 PhaseCoordination.Limits limits) {
        return new Permit(id, population, FRAME, self.body(), self.version(), self.time(), 2, List.of(peer), limits);
    }

    private static void expectPermitRefusal(ActorExecution actor, AvoidanceSnapshot snapshot,
                                            Permit permit, Status expected) {
        try {
            actor.execution().proposeCoordinated(actor.driver().current, .125, snapshot, actor.index(),
                true, actor.plane(), permit);
            throw new AssertionError("stale or over-budget permit was accepted");
        } catch (ExecutionException failure) {
            require(failure.status() == expected, "permit refusal status " + failure.status());
        }
    }

    private static void stop(ActorExecution actor) {
        actor.execution().requestInterruption();
        var proposal = actor.execution().propose(actor.driver().current, .125);
        var command = proposal.command().orElseThrow();
        require(command.kind() == CommandKind.INTERRUPT, "explicit stop after the permitted phase");
        var stopped = settle(actor.execution(), actor.driver(), proposal, command.coordination());
        require(stopped.phase() == Phase.INTERRUPTED && stopped.authority() == Authority.FREE,
            "observed stop releases authority");
    }

    private static Receipt echo(Receipt receipt, Optional<Revision> permit) {
        return new Receipt(receipt.execution(), receipt.sequence(), receipt.disposition(), receipt.issue(),
            receipt.movement(), receipt.observation(), receipt.regionalRevision(), receipt.regionalContinuation(), permit,
            receipt.steeringBoundary());
    }

    private static void stopAtJunction(MovementExecution execution, ExecutionDriver driver, Separation separation,
                                       AvoidanceSnapshot.Projection projection, Bounds coverage, Status expected) {
        for (int step = 0; step < 128; ++step) {
            var advance = execution.propose(driver.current, .125);
            var command = advance.command().orElseThrow(() -> new AssertionError(advance.toString()));
            settle(execution, driver, advance);
            if (command.phaseFinal()) {
                var current = driver.current;
                var source = current.source();
                var observed = expected == Status.STALE
                    ? new Observation(current.body(), source, current.version() - 1, current.time(),
                        current.state(), current.owner())
                    : current;
                var snapshot = new AvoidanceSnapshot.Metadata(source, new Revision(199, current.version()), FRAME, coverage,
                    current.time(), current.time());
                var built = AvoidanceSnapshot.build(snapshot, List.of(actor(observed)), separation, projection,
                    new AvoidanceSnapshot.Limits(1000, 65_536, 8, 2, 4096));
                try (var population = built.snapshot().orElseThrow(() -> new AssertionError(built.toString()))) {
                    var refused = execution.proposeAvoiding(current, .125, population, 0, expected == Status.STALE);
                    require(refused.command().isEmpty() && refused.report().movement() == expected
                        && refused.report().authority() == Authority.OWNED
                        && refused.report().interruptionRequested(), "refusal retains authority " + refused);
                }
                var stop = execution.propose(current, .125);
                var interrupt = stop.command().orElseThrow();
                require(interrupt.kind() == CommandKind.INTERRUPT, "stop command follows the refusal");
                var finalReport = settle(execution, driver, stop);
                require(finalReport.phase() == Phase.INTERRUPTED && finalReport.authority() == Authority.FREE,
                    "only the applied stop frees the body");
                return;
            }
        }
        throw new AssertionError("Avoidance fixture did not reach a junction");
    }

    private static MovementExecution.Report settle(MovementExecution execution, ExecutionDriver driver, Proposal proposal) {
        return settle(execution, driver, proposal, Optional.empty());
    }

    private static MovementExecution.Report settle(MovementExecution execution, ExecutionDriver driver, Proposal proposal,
                                                  Optional<Revision> permit) {
        var command = proposal.command().orElseThrow();
        return execution.acknowledge(echo(apply(execution, driver, command), permit));
    }

    static Receipt apply(MovementExecution execution, ExecutionDriver driver, Command command) {
        var references = ExecutionDriver.references(execution, command);
        return driver.apply(command, references, state -> {
            var phase = command.phase();
            var observed = poseAt(phase.initial(), phase.terminal(), phase.duration(), command.end());
            require(observed == references.end().hostState(), "host pose matches the planned reference");
            return withPose(state, observed);
        });
    }

    private static Actor actor(Observation observation) {
        var p = observation.state().position();
        var envelope = new Bounds(new Vec3(p.x() - .08, p.y() - .08, p.z() - .08),
            new Vec3(p.x() + .08, p.y() + .08, p.z() + .08));
        return new Actor(observation, envelope, true);
    }

    private static Actor independent(Observation clock, Vec3 position) {
        var state = new State(position, REST, OptionalLong.empty(), 0);
        var sampled = actor(new Observation(99, clock.source(), clock.version(), clock.time(), state, Optional.empty()));
        return new Actor(sampled.observation(), sampled.envelope(), false);
    }

    private static void drive(Admission admitted, Host host, long body, Revision source, State start, State goal) {
        drive(admitted, host, body, source, start, goal, true);
    }

    private static void drive(Admission admitted, Host host, long body, Revision source, State start, State goal,
                              boolean adjustable) {
        drive(admitted, host, new ExecutionDriver(body, source, start), goal, adjustable);
    }

    static void drive(Admission admitted, Host host, ExecutionDriver driver, State goal,
                      boolean adjustable) {
        require(admitted.status() == Status.READY && admitted.committed(), admitted.toString());
        var execution = admitted.execution().orElseThrow();
        for (int step = 0; step < 2048; ++step) {
            var proposal = execution.propose(driver.current, .125);
            if (host.stale || host.collision) {
                var expected = host.stale ? Status.STALE : Status.REFUSED;
                require(proposal.command().isEmpty() && driver.effects == 0
                    && proposal.report().authority() == Authority.FREE
                    && proposal.report().movement() == expected, "refused oriented phase " + proposal);
                require(host.stale ? host.sweep == null : host.sweep != null, "refusal boundary");
                if (host.sweep != null) {
                    expired(host.sweep);
                }
                return;
            }
            var command = proposal.command().orElseThrow(() -> new AssertionError(proposal + " after " + host.observations + " observations, " + host.turns + " turns, sweep " + (host.sweep != null)));
            require(command.execution().equals(EXECUTION), "authority changed");
            var report = settle(execution, driver, proposal);
            if (report.phase() == Phase.COMPLETED) {
                require(report.authority() == Authority.FREE && host.poseSamples > 0
                    && report.arrival().orElseThrow().state().hostState() == goal.hostState(), "oriented arrival " + report);
                if (adjustable) {
                    require(host.turns > 0 && host.interior, "editable junction must have applied a turn");
                    expired(host.sweep);
                }
                return;
            }
        }
        throw new AssertionError("Oriented execution exceeded the fixture horizon");
    }

    private static void expired(Trajectory sweep) {
        try {
            sweep.sample(0);
            throw new AssertionError("Trajectory escaped its callback");
        } catch (IllegalStateException expected) {
            // Only the synchronous validator owns the native token.
        }
    }

    private static State withPose(State state, long pose) {
        return new State(state.position(), state.velocity(), state.support(), pose);
    }

    private static double angle(long pose) {
        return pose < POSE_OFFSET / 2 ? 0 : (pose - POSE_OFFSET) / SCALE;
    }

    static long poseAt(State initial, State terminal, double duration, double time) {
        if (time == 0 || initial.hostState() == terminal.hostState()) {
            return initial.hostState();
        }
        if (time == duration) {
            return terminal.hostState();
        }
        var start = angle(initial.hostState());
        var end = angle(terminal.hostState());
        return POSE_OFFSET + Math.round((start + (end - start) * time / duration) * SCALE);
    }

    static final class Host implements OrientedFollowing.Host {
        private final boolean predict;
        private final boolean stale;
        private final boolean collision;
        private final boolean adaptive;
        private final MovementValidator physical;
        int turns;
        int observations;
        int poseSamples;
        boolean interior;
        Trajectory sweep;

        Host(boolean predict, boolean stale, boolean collision) {
            this(predict, stale, collision, null);
        }

        Host(MovementValidator physical) {
            this(false, false, false, physical);
        }

        private Host(boolean predict, boolean stale, boolean collision, MovementValidator physical) {
            this.predict = predict;
            this.stale = stale;
            this.collision = collision;
            this.adaptive = physical != null;
            this.physical = physical;
        }

        @Override
        public Observed observe(Observation body, long available) {
            ++observations;
            var epoch = new Epoch(FRAME, body.time());
            var p = body.state().position();
            var target = new Target(new Vec3(p.x(), p.y(), p.z() + 3), null);
            var independent = new Target(new Vec3(p.x() + 3, p.y(), p.z()), null);
            var theta = angle(body.state().hostState());
            var facing = new FacingObservation(new Vec3(Math.sin(theta), 0, Math.cos(theta)), REST, epoch, UP);
            var prediction = predict ? new Displacement(new Vec3(2, 0, 0), 1, epoch) : null;
            return new Observed(Status.READY, new Snapshot(body.body(), body.source(),
                stale ? body.version() + 1 : body.version(), facing, target, independent, prediction), 1);
        }

        @Override
        public Endpoint resolve(Locomotion input, State guide, long available) {
            var angular = input.angularVelocity().orElseThrow();
            if (turns == 0) {
                require(angular.y() > 0 && angular.y() <= input.maximumAngularSpeed()
                    && input.velocity().isPresent() == adaptive, "turn toward lateral target or forecast " + input);
            }
            ++turns;
            var theta = angle(input.observed().state().hostState()) + angular.y() * input.duration() * .5;
            var state = new State(guide.position(), input.velocity().orElse(guide.velocity()), guide.support(),
                POSE_OFFSET + Math.round(theta * SCALE));
            return new Endpoint(Status.READY, state, 1);
        }

        @Override
        public Proof validate(Locomotion input, MovementPhase phase, Trajectory trajectory, long available) {
            sweep = trajectory;
            var sample = trajectory.sample(phase.duration() / 2).value().orElseThrow();
            var bounds = trajectory.bounds(0, phase.duration()).value().orElseThrow();
            if (physical != null) {
                var proof = physical.validate(input.observed().body(), phase, bounds, available);
                if (proof.status() != Status.READY) {
                    return new Proof(proof.status(), input.observed().source(), Coverage.WHOLE_MOVEMENT, proof.work());
                }
            }
            if (phase.initial().hostState() != phase.terminal().hostState()) {
                require(sample.hostState() != phase.initial().hostState()
                    && sample.hostState() != phase.terminal().hostState(), "interior pose reaches the sweep validator");
                interior = true;
            }
            return new Proof(collision && interior ? Status.COLLISION : Status.READY,
                input.observed().source(), Coverage.WHOLE_MOVEMENT, 1);
        }

        PoseSample sample(PoseRequest request, double time, long available) {
            ++poseSamples;
            return new PoseSample(Status.READY,
                poseAt(request.initial(), request.terminal(), request.duration(), time), 1);
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
