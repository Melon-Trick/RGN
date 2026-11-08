// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.OptionalDouble;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.Observation;
import rgn.GroundExecution.Phase;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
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
        volume(VolumePlanner.load(library));
        System.out.println("Oriented following Java: independent Ground cap, Volume forecast, receipts, stale and sweep");
    }

    private static Options options(Host host, long bytes) {
        var settings = new Settings(null, 0, 64, List.of(),
            new VelocityLimits(3, 8, 0, 1, OptionalDouble.empty(), 1, 0),
            new Limits(0, 4, 8, 3, 32, 65_536, 0, 65_536, 65_536, bytes));
        var axes = new Axes(null, null, host.predict ? "rgn.look-ahead" : "rgn.face-target",
            host.predict ? FacingTarget.TRANSLATION : FacingTarget.INDEPENDENT,
            null, UP, null, host.predict ? new PredictionSettings(4, OptionalDouble.empty()) : null,
            null, OptionalDouble.empty(), new FacingSettings(2, 3, 12));
        return new Options(new NavigationOptions(null, settings), axes, FRAME, host, host::sample);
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
            var references = ExecutionDriver.references(execution, command);
            var receipt = driver.apply(command, references, state -> {
                var phase = command.phase();
                var observedPose = poseAt(phase.initial(), phase.terminal(), phase.duration(), command.end());
                require(observedPose == references.end().hostState(), "native reference matches independent pose replay");
                return withPose(state, observedPose);
            });
            var report = execution.acknowledge(receipt);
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
        private int turns;
        private int observations;
        private boolean interior;
        private Trajectory sweep;

        Host(boolean predict, boolean stale, boolean collision) {
            this.predict = predict;
            this.stale = stale;
            this.collision = collision;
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
                    && input.velocity().isEmpty(), "turn toward lateral target or forecast " + input);
            }
            ++turns;
            var theta = angle(input.observed().state().hostState()) + angular.y() * input.duration() * .5;
            return new Endpoint(Status.READY, withPose(guide, POSE_OFFSET + Math.round(theta * SCALE)), 1);
        }

        @Override
        public Proof validate(Locomotion input, GroundPlanner.Phase phase, Trajectory trajectory, long available) {
            sweep = trajectory;
            var sample = trajectory.sample(phase.duration() / 2).value().orElseThrow();
            require(trajectory.bounds(0, phase.duration()).value().isPresent(), "bounded translation");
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
