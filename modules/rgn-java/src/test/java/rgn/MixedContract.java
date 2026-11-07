// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Disposition;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Receipt;
import rgn.GroundHost.Sample;
import rgn.GroundHost.Validation;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.EndpointSupport;
import rgn.GroundRequest.Mesh;
import rgn.GroundRequest.Metric;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Settings;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Strategy;
import rgn.GroundRequest.Triangle;
import rgn.GroundRequest.Up;
import rgn.GroundRequest.Vec3;
import rgn.MixedRequest.Port;
import rgn.MixedRequest.Volume;
import rgn.VolumeHost.Classification;
import rgn.VolumeHost.Region;
import rgn.VolumeRequest.Domain;
import rgn.VolumeRequest.Variant;

import static rgn.ExecutionDriver.expectRetained;
import static rgn.ExecutionDriver.references;

public final class MixedContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision EXECUTION = new Revision(10, 1);
    private static final double STEP = .125;
    private static final double ERROR = 1e-6;
    private static final List<Long> MODELS = List.of(3L, 4L, 5L, 6L, 3L);

    private MixedContract() {}

    public static void main(String[] args) throws Exception {
        var planner = MixedPlanner.load(Path.of(args[0]));
        journey(planner, false);
        journey(planner, true);
        failures(planner);
        System.out.println("mixed Java: arrival, airborne receipt reconciliation, callbacks, ports, quotas");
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
        var mesh = new Mesh(List.of(new Triangle(a, b, c), new Triangle(a, c, d),
            new Triangle(e, f, g), new Triangle(e, g, h)), ZERO, Up.POSITIVE_Y,
            new Bounds(new Vec3(-1, -1, -4), new Vec3(17, 4, 4)), .25, .125, 1, .125, .25,
            1e-5, 45, 1.3F, 12, 0, 0, 6);
        var limits = new GroundRequest.Limits(work, bytes, 1 << 24, 1 << 22, 1 << 20,
            1024, 1 << 22, 1024, 2048, 1 << 22, 1 << 20, 1 << 18,
            16, 1 << 20, 1 << 20, 1 << 18, choices);
        var ground = new GroundRequest(new Revision(1, 1), new Revision(2, 1), 42, mesh,
            new Vec3(0, -10, 0), ground(1), ground(15),
            List.of(move(3, Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED, 4)),
            new Settings(Strategy.A_STAR, 1, 1, ERROR, ERROR, ERROR, STEP), limits);
        var air = new Volume(new Domain(new Vec3(3, 2, -2), new Bounds(ZERO, new Vec3(10, 4, 4)), 3),
            List.of(new Variant(ZERO, 0)),
            List.of(new VolumeRequest.Move(move(5, Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN, 10), 40)),
            1 << 20, 1 << 20, 1024, 1 << 20, 1 << 20, 64);
        return new MixedRequest(ground, air,
            new Port(ground(3), localAir(1), move(4, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY, 5)),
            new Port(ground(13), localAir(9), move(6, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY, 5)));
    }

    private static Move move(long id, Contact contact, EndpointSupport endpoints, double range) {
        return new Move(new Revision(id, 1), 20, 40, range, 2, range, 2, 1, 0, 0,
            Metric.SPATIAL, contact, endpoints);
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

    private static void journey(MixedPlanner planner, boolean stop) {
        var request = fixture(4096, 4_000_000, 4);
        var ground = request.ground();
        var world = new Host();
        try (var plan = planner.open(request, world, world::classify)) {
            int classified = world.classifications;
            int sampled = world.samples;
            var report = plan.report();
            for (int i = 0; report.status() == Status.PLANNING && i < 128; ++i) {
                report = plan.advance(32);
            }
            require(report.status() == Status.READY && report.phases() == MODELS.size()
                && report.duration() == 10 && report.cost() == 10, "same five mixed phases as C");
            var previous = ground.start();
            for (int i = 0; i < MODELS.size(); ++i) {
                var phase = plan.phase(i).orElseThrow();
                require(phase.model().identity() == MODELS.get(i) && phase.initial().equals(previous),
                    "exact world-space phase continuity and model identity");
                previous = phase.terminal();
            }
            require(previous.equals(ground.goal()), "exact terminal anchor");

            var host = new ExecutionDriver(ground.body(), ground.world(), ground.start());
            var execution = plan.admit(EXECUTION);
            int transitions = 0;
            boolean uncertain = false;
            for (int tick = 0; tick < 128; ++tick) {
                var proposal = execution.propose(host.current, STEP);
                var command = proposal.command().orElseThrow();
                require(command.execution().equals(EXECUTION) && proposal.report().authority() == Authority.UNKNOWN,
                    "same authority across the journey");
                if (command.kind() == CommandKind.TRANSITION) {
                    ++transitions;
                }
                var applied = host.apply(command, references(execution, command), MixedContract::observeContact);
                if (stop && !uncertain && command.kind() == CommandKind.ADVANCE
                    && command.phase().model().identity() == 5) {
                    uncertain = true;
                    var unknown = new Receipt(command.execution(), command.sequence(), Disposition.UNKNOWN,
                        Issue.NONE, Status.READY, Optional.empty());
                    require(execution.acknowledge(unknown).authority() == Authority.UNKNOWN,
                        "unknown receipt pins mixed authority");
                    expectRetained(plan);
                    require(execution.requestInterruption().interruptionRequested()
                        && execution.propose(host.current, STEP).command().isEmpty(), "stop waits without replay");
                }
                var after = execution.acknowledge(applied);
                if (after.phase() == GroundExecution.Phase.INTERRUPTED || after.phase() == GroundExecution.Phase.COMPLETED) {
                    break;
                }
            }
            var settled = execution.report();
            require(settled.authority() == Authority.FREE && host.current.owner().isEmpty()
                && classified > 0 && classified == world.classifications && sampled > 0 && sampled == world.samples
                && world.validations > 0, "construction queries end while swept validation remains live");
            if (stop) {
                require(uncertain && settled.phase() == GroundExecution.Phase.INTERRUPTED
                    && settled.arrival().isEmpty() && transitions == 2, "interrupted while airborne");
            } else {
                var arrival = settled.arrival().orElseThrow();
                require(transitions == 4 && arrival.equals(host.current) && arrival.time() == report.duration()
                    && Math.abs(arrival.state().position().x() - ground.goal().position().x()) < ERROR
                    && arrival.state().support().equals(ground.goal().support()), "observed landing and arrival");
            }
        }
    }

    private static void failures(MixedPlanner planner) {
        var host = new Host();
        reject(planner, fixture(1, 4_000_000, 4), host, Status.MEMORY_LIMIT, null);
        reject(planner, fixture(4096, 4_000_000, 3), host, Status.MEMORY_LIMIT, null);
        reject(planner, fixture(4096, 4, 4), host, Status.WORK_LIMIT, null);
        require(host.samples == 0 && host.classifications == 0, "preflight before host queries");
        var request = fixture(4096, 4_000_000, 4);
        var wrong = new Port(request.departure().ground(), ground(4), request.departure().transfer());
        reject(planner, new MixedRequest(request.ground(), request.volume(), wrong, request.arrival()),
            host, Status.INVALID, null);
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
    }

    private static void reject(MixedPlanner planner, MixedRequest request, Host host, Status status, Throwable cause) {
        try (var unexpected = planner.open(request, host, host::classify)) {
            throw new AssertionError("Expected mixed rejection: " + status + ", got " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == status && error.getCause() == cause, "explicit rejection " + status);
        }
    }

    private static final class Host implements GroundHost {
        int samples, classifications, validations;
        RuntimeException classifyFailure;
        Status classifyStatus = Status.READY;
        boolean refuseTransfer;

        @Override
        public Sample sample(int polygon, Vec3 point, long availableWork) {
            ++samples;
            return new Sample(Status.READY, observeContact(new State(new Vec3(point.x(), .5, point.z()),
                ZERO, OptionalLong.empty(), 0)), 1);
        }

        Classification classify(Bounds bounds, long availableWork) {
            ++classifications;
            if (classifyFailure != null) {
                throw classifyFailure;
            }
            require(bounds.minimum().x() == 0 && bounds.maximum().x() == 10, "local classifier bounds");
            return new Classification(classifyStatus, Region.FREE, 1);
        }

        @Override
        public Validation validate(long body, Phase phase, Bounds bounds, long availableWork) {
            ++validations;
            require(body == 42, "shared body");
            if (phase.model().identity() == 5) {
                require(bounds.minimum().x() >= 3 && bounds.minimum().y() >= 2, "world-space sweep");
            }
            var collision = phase.model().identity() == 3 && !phase.initial().support().equals(phase.terminal().support())
                || refuseTransfer && (phase.model().identity() == 4 || phase.model().identity() == 6);
            return new Validation(collision ? Status.COLLISION : Status.READY, 1);
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
