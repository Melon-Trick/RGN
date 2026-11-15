// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.dsl.GroundNavigation.World;
import rgn.dsl.GroundNavigation;
import rgn.dsl.GroundProfile;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.motion.following.PathFollowing.Admission;
import rgn.motion.following.PathFollowing.Guide;
import rgn.motion.following.PathFollowing.Limits;
import rgn.motion.following.PathFollowing.Permissions;
import rgn.motion.following.PathFollowing.Request;
import rgn.motion.following.PathFollowing.Settings;
import rgn.motion.following.PathFollowing.VelocityLimits;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundProfileHandle.NamedMove;
import rgn.navigation.ground.GroundProfileHandle.SetupLimits;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.volume.VolumePlanner;
import rgn.support.Revision;
import rgn.support.Status;

final class FollowingContract {
    private static final Revision EXECUTION = new Revision(65, 1);
    private static final long ADMISSION_WORK = 65_536;
    private static final double STEP = .125;

    private FollowingContract() {}

    static void run(Path library) throws Exception {
        var ground = GroundPlanner.load(library);
        directOptions(ground, VolumePlanner.load(library));
        ground(ground, false);
        ground(ground, true);
        volume(VolumePlanner.load(library), false);
        volume(VolumePlanner.load(library), true);
        System.out.println("Following Java: revision-bound admission, observed Ground/Volume recovery and stop");
    }

    private static void directOptions(GroundPlanner ground, VolumePlanner volume) {
        var groundRequest = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var groundHost = new GroundContract.Host(.5);
        var settings = options(false).following();
        long wire = NativeContext.linearFollowingInputBytes() + settings.strategy().length() +
                    settings.weights().size() * Double.BYTES;
        try (var unexpected = ground.openWithOptions(
                 groundRequest, groundHost,
                 new NavigationOptions(null, withWire(settings, wire - 1)))) {
            throw new AssertionError("Accepted a short following input cap " + unexpected.report());
        } catch (NavigationPlan.PlanningException error) {
            require(error.report().status() == Status.MEMORY_LIMIT && groundHost.samples() == 0,
                    "following wire checked before Ground sampling");
        }
        var exact = new NavigationOptions(null, withWire(settings, wire));
        try (var plan = ground.openWithOptions(groundRequest, groundHost, exact)) {
            GroundContract.finish(plan, Status.READY);
            var guide = plan.followingGuide().orElseThrow();
            drive(plan.follow(request(guide, List.of(), 4096, ADMISSION_WORK)), guide,
                  groundRequest.body(), groundRequest.world(), groundRequest.start(),
                  groundRequest.goal(), false, () -> {});
        }
        var volumeRequest = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var volumeHost = new VolumeContract.Host();
        volumeHost.solid = true;
        try (var plan = volume.openWithOptions(volumeRequest, volumeHost, exact)) {
            GroundContract.finish(plan, Status.READY);
            var guide = plan.followingGuide().orElseThrow();
            drive(plan.follow(request(guide, List.of(), 4096, ADMISSION_WORK)), guide,
                  volumeRequest.body(), volumeRequest.world(), volumeRequest.start(),
                  volumeRequest.goal(), false, () -> {});
        }
    }

    private static Settings withWire(Settings settings, long bytes) {
        var limits = settings.limits();
        return new Settings(settings.strategy(), settings.lookAheadDistance(),
                            settings.maximumPhaseCost(), settings.weights(), settings.velocity(),
                            new Limits(limits.maximumLookAheadPhases(), limits.maximumModels(),
                                       limits.maximumFixedJunctions(), limits.maximumCandidates(),
                                       limits.maximumKeyBytes(), limits.maximumScratchBytes(),
                                       limits.maximumRecoveryPhases(), limits.maximumPolicyBytes(),
                                       limits.maximumConfigurationBytes(), bytes));
    }

    static NavigationOptions options(boolean smooth) {
        var following = new Settings("rgn.seek", 1, 64, List.of(1.0, .5, 0.0),
            new VelocityLimits(3, 8, 0, 1, OptionalDouble.empty(), 1, 0),
            new Limits(2, 4, 8, 3, 32, 65_536, 2, 65_536, 65_536, 4096));
        var smoothing = smooth ? new PlanSmoothing.Settings(List.of(PlanSmoothing.Strategy.GREEDY_SHORTCUT),
            new PlanSmoothing.Limits(1, 1024, 32, 64, 4, 4, 65_536, 65_536), Optional.empty()) : null;
        return new NavigationOptions(smoothing, following);
    }

    private static Request request(Guide guide, List<Long> fences, long bytes, long work) {
        return new Request(new Permissions(guide, new Revision(66, 1), List.of(0L), fences),
            new Revision(67, 1), EXECUTION, bytes, 4096, work);
    }

    private static void ground(GroundPlanner planner, boolean fenced) {
        var request = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var host = new GroundContract.Host(.5);
        var options = options(!fenced);
        var profile = GroundProfile.profile()
            .movements(List.of(new NamedMove("surface", request.moves().getFirst())), List.of("surface"))
            .routing(request.settings())
            .limits(request.limits()).following(options.following());
        if (!fenced) {
            profile.smoothing(options.smoothing());
        }
        var navigation = new GroundNavigation(planner);
        var setup = new SetupLimits(65_536, 4096, 64, 4096, 4096);
        try (var resolved = profile.resolve(planner, new Revision(112, 1), new Revision(113, 1), setup);
             var plan = navigation.agent(request.body()).usingProfile(resolved)
            .in(new World(request.world(), request.mesh(), request.gravity()))
            .from(request.start()).goal(request.goal()).open(request.request(), host)) {
            resolved.close();
            var report = plan.report();
            for (int slice = 0; slice < 1024 && report.status() == Status.PLANNING; ++slice) {
                report = plan.advance(8);
            }
            require(report.status() == Status.READY && report.phases() >= 2, "Ground following needs a junction " + report);
            var guide = plan.followingGuide().orElseThrow();
            if (!fenced) {
                var revised = new Revision(guide.revision().identity(), guide.revision().revision() + 1);
                var smoothing = new PlanSmoothing.Input(guide.revision(), new Revision(68, 1), revised,
                    List.of(0L), List.of(1L), true, 65_536, 65_536);
                require(plan.smooth(smoothing).committed(), "publish guide after smoothing");
                refused(plan.follow(request(guide, List.of(), 4096, ADMISSION_WORK)), Status.STALE);
                guide = plan.followingGuide().orElseThrow();
                require(guide.revision().equals(revised) && guide.phaseCount() >= 2, "version after smoothing");
            }
            refused(plan.follow(request(guide, List.of(), 0, ADMISSION_WORK)), Status.MEMORY_LIMIT);
            refused(plan.follow(request(guide, List.of(), 4096, 0)), Status.WORK_LIMIT);
            var admitted = plan.follow(request(guide, fenced ? List.of(1L) : List.of(), 4096, ADMISSION_WORK));
            drive(admitted, guide, request.body(), request.world(), request.start(), request.goal(), fenced, () -> {});
        }
    }

    private static void volume(VolumePlanner planner, boolean blocked) {
        var request = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var snapshot = new VolumeContract.Host();
        snapshot.solid = true;
        var live = new VolumeContract.Host();
        live.solid = true;
        var setup = new VolumePlanner.SessionInput(request, new Revision(70, 1), new Revision(71, 1),
            1 << 20, 512);
        try (var session = planner.openSessionWithOptions(setup, IncrementalStrategy.LPA_STAR, snapshot,
                live::validate, options(false))) {
            var report = session.report();
            for (int slice = 0; slice < 1024 && report.plan().status() == Status.PLANNING; ++slice) {
                report = session.advance(8);
            }
            require(report.plan().status() == Status.READY && report.plan().phases() >= 2,
                "Volume following needs a junction " + report);
            var guide = session.followingGuide().orElseThrow();
            refused(session.follow(request(new Guide(guide.revision(), guide.phaseCount(), guide.episode() + 1),
                List.of(), 4096, ADMISSION_WORK)), Status.STALE);
            var admitted = session.follow(request(guide, List.of(), 4096, ADMISSION_WORK));
            drive(admitted, guide, request.body(), request.world(),
                request.start(), request.goal(), blocked, () -> {
                    if (blocked) {
                        live.validateStatus = Status.COLLISION;
                    }
                });
        }
    }

    private static void drive(Admission admitted, Guide guide, long body, Revision world, State start, State goal,
                              boolean stop, Runnable onDeviation) {
        require(admitted.status() == Status.READY && admitted.committed()
            && admitted.policy().orElseThrow().guide().equals(guide.revision())
            && admitted.policy().orElseThrow().residentBytes() > 0
            && admitted.report().orElseThrow().authority() == Authority.FREE, admitted.toString());
        var execution = admitted.execution().orElseThrow();
        var driver = new ExecutionDriver(body, world, start);
        boolean deviated = false;
        boolean recovered = false;
        long before = 0;
        for (int step = 0; step < 2048; ++step) {
            var proposal = execution.propose(driver.current, STEP);
            if (proposal.command().isEmpty()) {
                require(stop && deviated && proposal.report().authority() == Authority.OWNED
                    && proposal.report().interruptionRequested(), "failed bridge retains authority " + proposal);
                var command = execution.propose(driver.current, STEP).command().orElseThrow();
                require(command.kind() == CommandKind.INTERRUPT, "explicit stop command after rejected bridge");
                var report = execution.acknowledge(driver.apply(command, null));
                require(report.phase() == Phase.INTERRUPTED && report.authority() == Authority.FREE
                    && report.work() >= before, "observed stop releases authority");
                return;
            }
            var command = proposal.command().orElseThrow();
            if (deviated && !recovered) {
                require(!stop && command.kind() == CommandKind.TRANSITION && command.execution().equals(EXECUTION)
                    && command.phase().initial().equals(driver.current.state()) && proposal.report().work() > before,
                    "bridge starts at exact observed state under the same grant " + command);
                recovered = true;
            }
            var receipt = driver.apply(command, ExecutionDriver.references(execution, command));
            var report = execution.acknowledge(receipt);
            if (report.phase() == Phase.COMPLETED) {
                require(deviated && recovered && !stop && report.authority() == Authority.FREE
                    && near(report.arrival().orElseThrow().state().position(), goal.position()),
                    "observed arrival after local recovery");
                return;
            }
            if (!deviated && command.phaseFinal() && !command.releasesAtPhaseEnd()) {
                var observed = driver.current;
                var state = observed.state();
                var velocity = state.velocity();
                var displaced = new State(state.position(), new Vec3(velocity.x(), velocity.y(), velocity.z() + .01),
                    state.support(), state.hostState());
                driver.current = new Observation(body, world, observed.version() + 1, observed.time(),
                    displaced, observed.owner());
                before = report.work();
                deviated = true;
                onDeviation.run();
            }
        }
        throw new AssertionError("Following execution exceeded the fixture horizon");
    }

    private static void refused(Admission admission, Status expected) {
        require(admission.status() == expected && !admission.committed() && admission.execution().isEmpty(),
            admission.toString());
    }

    private static boolean near(Vec3 actual, Vec3 expected) {
        return Math.abs(actual.x() - expected.x()) < 1e-6 && Math.abs(actual.y() - expected.y()) < 1e-6
            && Math.abs(actual.z() - expected.z()) < 1e-6;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
