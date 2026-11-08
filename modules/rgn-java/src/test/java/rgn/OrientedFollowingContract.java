// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Proposal;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroupStart.Actor;
import rgn.GroupStart.Separation;
import rgn.OrientedFollowing.Avoidance;
import rgn.OrientedFollowing.Axes;
import rgn.OrientedFollowing.FacingTarget;
import rgn.OrientedFollowing.Observed;
import rgn.OrientedFollowing.Options;
import rgn.OrientedFollowing.PoseRequest;
import rgn.OrientedFollowing.PoseSample;
import rgn.OrientedFollowing.Snapshot;
import rgn.PathFollowing.Admission;
import rgn.PathFollowing.Guide;
import rgn.PathFollowing.Limits;
import rgn.PathFollowing.Permissions;
import rgn.PathFollowing.Request;
import rgn.PathFollowing.Settings;
import rgn.PathFollowing.VelocityLimits;
import rgn.Steering.Displacement;
import rgn.Steering.Epoch;
import rgn.Steering.FacingObservation;
import rgn.Steering.FacingSettings;
import rgn.Steering.PredictionSettings;
import rgn.Steering.Target;
import rgn.SteeringPhase.Coverage;
import rgn.SteeringPhase.Endpoint;
import rgn.SteeringPhase.Locomotion;
import rgn.SteeringPhase.Proof;
import rgn.SteeringPhase.Trajectory;

final class OrientedFollowingContract {
    private static final Revision FRAME = new Revision(191, 1);
    private static final Revision EXECUTION = new Revision(192, 1);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final double SCALE = 1_000_000;
    private static final long POSE_OFFSET = 10_000_000;

    private OrientedFollowingContract() {}

    static void run(Path library) throws Exception {
        var ground = GroundPlanner.load(library);
        ground(ground, false, false);
        ground(ground, true, false);
        ground(ground, false, true);
        var volume = VolumePlanner.load(library);
        volume(volume);
        sharedAvoidance(ground, volume);
        System.out.println("Oriented following Java: independent Ground cap, Volume forecast, receipts, stale and sweep");
        System.out.println("Avoidance snapshot Java: shared Ground/Volume proposals, quotas, closure and observed stops");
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

    private static Request admission(Guide guide) {
        return new Request(new Permissions(guide, new Revision(193, 1), List.of(0L), List.of()),
            new Revision(194, 1), EXECUTION, 4096, 4096, 65_536);
    }

    private static void ground(GroundPlanner planner, boolean stale, boolean collision) {
        var request = GroundContract.request(12, 1024, 4_000_000, 3.25);
        var geometry = new GroundContract.Host(.5);
        var host = new Host(false, stale, collision);
        if (!stale && !collision) {
            try (var unexpected = planner.openWithOrientedFollowing(request, geometry, options(host, 1))) {
                throw new AssertionError(unexpected.report());
            } catch (GroundPlanner.PlanningException error) {
                require(error.report().status() == Status.MEMORY_LIMIT, "oriented wire quota " + error);
            }
        }
        try (var plan = planner.openWithOrientedFollowing(request, geometry, options(host, 4096))) {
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

    private static void volume(VolumePlanner planner) {
        var request = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var geometry = new VolumeContract.Host();
        geometry.solid = true;
        var host = new Host(true, false, false);
        var input = new VolumePlanner.SessionInput(request, new Revision(195, 1), new Revision(196, 1), 1 << 20, 512);
        try (var session = planner.openSessionWithOrientedFollowing(input, NavigationSession.Strategy.LPA_STAR,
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

    private static void sharedAvoidance(GroundPlanner ground, VolumePlanner volume) {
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
        try (var plan = ground.openWithOrientedFollowing(request, groundGeometry, options(groundHost, 4096));
             var session = volume.openSessionWithOrientedFollowing(setup, NavigationSession.Strategy.LPA_STAR,
                 volumeGeometry, volumeGeometry::validate, options(volumeHost, 4096))) {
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
            var snapshot = new GroupStart.Snapshot(self.source(), new Revision(199, 1), FRAME, coverage, 0, 0);
            var separation = new Separation(2, 2, .5, .01);
            var projection = new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 1e-8, 1e-8, 1e-9);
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
                    new GroundExecution.AvoidancePlane(UP, 0, 0));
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

    private static void stopAtJunction(GroundExecution execution, ExecutionDriver driver, Separation separation,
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
                var snapshot = new GroupStart.Snapshot(source, new Revision(199, current.version()), FRAME, coverage,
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

    private static GroundExecution.Report settle(GroundExecution execution, ExecutionDriver driver, Proposal proposal) {
        var command = proposal.command().orElseThrow();
        var references = ExecutionDriver.references(execution, command);
        return execution.acknowledge(driver.apply(command, references, state -> {
            var phase = command.phase();
            var observed = poseAt(phase.initial(), phase.terminal(), phase.duration(), command.end());
            require(observed == references.end().hostState(), "host pose matches the planned reference");
            return withPose(state, observed);
        }));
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
        require(admitted.status() == Status.READY && admitted.committed(), admitted.toString());
        var driver = new ExecutionDriver(body, source, start);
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
                require(report.authority() == Authority.FREE && host.turns > 0 && host.interior
                    && report.arrival().orElseThrow().state().hostState() == goal.hostState(), "oriented arrival " + report);
                expired(host.sweep);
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

    private static long poseAt(State initial, State terminal, double duration, double time) {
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

    private static final class Host implements OrientedFollowing.Host {
        private final boolean predict;
        private final boolean stale;
        private final boolean collision;
        private final boolean adaptive;
        private final GroundHost.Validator physical;
        private int turns;
        private int observations;
        private boolean interior;
        private Trajectory sweep;

        Host(boolean predict, boolean stale, boolean collision) {
            this(predict, stale, collision, null);
        }

        Host(GroundHost.Validator physical) {
            this(false, false, false, physical);
        }

        private Host(boolean predict, boolean stale, boolean collision, GroundHost.Validator physical) {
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
        public Proof validate(Locomotion input, GroundPlanner.Phase phase, Trajectory trajectory, long available) {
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
