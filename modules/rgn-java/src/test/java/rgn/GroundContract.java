// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Report;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.EndpointSupport;
import rgn.GroundRequest.Limits;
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
import rgn.dsl.GroundNavigation;
import rgn.dsl.GroundNavigation.World;
import rgn.dsl.GroundProfile;

public final class GroundContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);

    private GroundContract() {}

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        try (var plan = planner.open(request(12, 1024, 4_000_000), new Host(.5))) {
            var report = finish(plan, Status.READY);
            var phase = plan.phase(0).orElseThrow();
            require(report.phases() == 1 && report.cost() == 2 && report.duration() == 2
                && phase.terminal().position().x() == 7 && plan.phase(1).isEmpty(), "C path parity");
            var wrongThread = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    plan.close();
                } catch (Throwable error) {
                    wrongThread.set(error);
                }
            });
            thread.start();
            thread.join();
            require(wrongThread.get() instanceof WrongThreadException, "owner thread");
        }
        fluentProfile(planner);
        var tall = new Host(1);
        try (var plan = planner.open(request(12, 1024, 4_000_000), tall)) {
            var failed = finish(plan, Status.NO_PATH);
            require(tall.validations > 0 && plan.phase(0).isEmpty(), "whole-body refusal");
            require(plan.cancel().equals(failed), "cancel leaves a terminal failure inspectable");
            try {
                plan.admit(new Revision(5, 1));
                throw new AssertionError("Refused plan was admitted");
            } catch (IllegalStateException expected) {
                require(plan.report().status() == Status.NO_PATH, "refusal retained");
            }
        }
        var slow = new Host(.5);
        try (var plan = planner.open(request(0, 1024, 4_000_000), slow)) {
            finish(plan, Status.NO_PATH);
            require(slow.validations == 0, "speed refusal before host validation");
        }
        var host = new Host(.5);
        expectFailure(planner, request(12, 0, 4_000_000), host, Status.MEMORY_LIMIT);
        expectFailure(planner, request(12, 1024, 0), host, Status.WORK_LIMIT);
        require(host.samples == 0, "quotas before callback");
        host.sampleStatus = Status.MISSING_DATA;
        expectFailure(planner, request(12, 1024, 4_000_000), host, Status.MISSING_DATA);
        host.sampleStatus = Status.STALE;
        expectFailure(planner, request(12, 1024, 4_000_000), host, Status.STALE);

        host = new Host(.5);
        var marker = new IllegalStateException("host query failed");
        try (var plan = planner.open(request(12, 1024, 4_000_000), host)) {
            host.onValidate = () -> {
                try {
                    plan.close();
                    throw new AssertionError("close from callback succeeded");
                } catch (IllegalStateException expected) {
                    throw marker;
                }
            };
            try {
                finish(plan, Status.CALLBACK_FAILURE);
                throw new AssertionError("Callback failure was lost");
            } catch (PlanningException error) {
                require(error.getCause() == marker && error.report().status() == Status.CALLBACK_FAILURE
                    && plan.phase(0).isEmpty(), "callback exception and reentry");
            }
        }
        System.out.println("PASS Java Ground parity, physics, quotas, callbacks, ownership");
        singleSmoothing(planner);
        GroundExecutionContract.run(planner);
        SampledSearchContract.run(planner);
        if (args.length == 2 && args[1].equals("measure")) {
            GroundExecutionContract.measure(planner);
        }
    }

    private static void fluentProfile(GroundPlanner planner) {
        var request = request(12, 1024, 4_000_000);
        var navigation = new GroundNavigation(planner);
        var profile = GroundProfile.profile().movements(request.moves()).routing(request.settings())
            .limits(request.limits()).build();
        var chain = navigation.agent(request.body()).usingProfile(profile)
            .in(new World(request.world(), request.mesh(), request.gravity()))
            .from(request.start());
        var host = new Host(.5);
        try {
            chain.open(request.request(), host);
            throw new AssertionError("Opened an incomplete fluent request");
        } catch (IllegalStateException expected) {
            require(host.validations == 0, "incomplete chain reaches no callbacks");
        }
        chain.goal(request.goal());
        for (int attempt = 0; attempt < 2; ++attempt) {
            var revisions = new Revision(request.request().identity(), request.request().revision() + attempt);
            var prior = host.validations;
            try (var plan = chain.open(revisions, host)) {
                var report = finish(plan, Status.READY);
                require(report.phases() == 1 && report.cost() == 2 && report.duration() == 2
                    && plan.phase(0).orElseThrow().terminal().equals(request.goal())
                    && host.validations > prior, "fluent request reaches native plan and host");
            }
        }
        for (boolean prepare : new boolean[] {false, true}) {
            try (var plan = chain.open(request.request(), host)) {
                var before = prepare ? finish(plan, Status.READY) : plan.report();
                var samples = host.samples;
                var validations = host.validations;
                var cancelled = plan.cancel();
                require(cancelled.status() == Status.CANCELLED && cancelled.work() == before.work()
                    && cancelled.phases() == 0 && cancelled.duration() == 0
                    && plan.cancel().equals(cancelled) && plan.report().equals(cancelled)
                    && plan.advance(8).equals(cancelled) && plan.phase(0).isEmpty(),
                    "cancelled plan stays inspectable and releases its prepared sequence");
                try {
                    plan.admit(new Revision(5, 1));
                    throw new AssertionError("Admitted a cancelled plan");
                } catch (IllegalStateException expected) {
                    require(host.samples == samples && host.validations == validations,
                        "cancellation and rejected admission call no host");
                }
            }
        }
        try (var plan = chain.open(request.request(), host)) {
            finish(plan, Status.READY);
            var execution = plan.admit(new Revision(6, 1));
            var before = execution.report();
            try {
                plan.cancel();
                throw new AssertionError("Cancelled after transferring execution");
            } catch (IllegalStateException expected) {
                require(execution.report().equals(before), "plan cancellation cannot interrupt execution");
            }
        }
    }

    private static void singleSmoothing(GroundPlanner planner) {
        var request = request(12, 1024, 4_000_000);
        var limits = new PlanSmoothing.Limits(1, 1024, 8, 4, 1, 0, 1 << 18, 1 << 18);
        var strategies = List.of(PlanSmoothing.Strategy.GRADIENT_DESCENT);
        var missingGradient = new PlanSmoothing.Settings(strategies, limits, Optional.empty());
        try (var unexpected = planner.openWithSmoothing(request, new Host(.5), missingGradient)) {
            throw new AssertionError("Accepted incomplete gradient settings " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == Status.INVALID, "incomplete gradient settings are invalid");
        }
        var gradient = new PlanSmoothing.Gradient(1, .125, .25, 1e-6, 8);
        var settings = new PlanSmoothing.Settings(strategies, limits, Optional.of(gradient));
        try (var plan = planner.openWithSmoothing(request, new Host(.5), settings)) {
            finish(plan, Status.READY);
            var sequence = plan.smoothingRevision().orElseThrow();
            var output = new Revision(sequence.identity(), sequence.revision() + 1);
            var input = new PlanSmoothing.Input(sequence, new Revision(9, 1), output, List.of(0L),
                List.of(), true, 1 << 18, 1024);
            var original = plan.phase(0).orElseThrow();
            var result = plan.smooth(input);
            require(result.status() == Status.READY && result.committed() && !result.changed()
                && result.completedPasses() == 1 && plan.phase(0).orElseThrow().equals(original),
                "a single gradient pass preserves a phase with no internal junction");
        }
    }

    private static Report finish(Plan plan, Status expected) {
        var report = plan.report();
        for (int slice = 0; slice < 1024 && report.status() == Status.PLANNING; ++slice) {
            report = plan.advance(8);
        }
        require(report.status() == expected, "expected " + expected + ", got " + report);
        System.out.println(report);
        return report;
    }

    private static void expectFailure(GroundPlanner planner, GroundRequest request, Host host,
                                      Status expected) {
        try (var unexpected = planner.open(request, host)) {
            throw new AssertionError("Accepted " + unexpected.report());
        } catch (PlanningException error) {
            require(error.report().status() == expected, error.toString());
        }
    }

    static GroundRequest request(double speed, long inputBytes, long work) {
        return request(speed, inputBytes, work, 8);
    }

    static GroundRequest request(double speed, long inputBytes, long work, double generationDistance) {
        var a = new Vec3(0, 0, -3);
        var b = new Vec3(0, 0, 3);
        var c = new Vec3(8, 0, 3);
        var d = new Vec3(8, 0, -3);
        var mesh = new Mesh(List.of(new Triangle(a, b, c), new Triangle(a, c, d)), ZERO,
            Up.POSITIVE_Y, new Bounds(new Vec3(-1, -1, -4), new Vec3(9, 4, 4)),
            .25, .125, 1, .125, .25, 1e-5, 45, 1.3F, 12, 0, 0, 6);
        var move = new Move(new Revision(3, 1), speed, 32, 8, 2, generationDistance, 2, 1, 0, 0,
            Metric.SPATIAL, Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED);
        var settings = new Settings(Strategy.A_STAR, 1, 1, 1e-6, 1e-6, 1e-6, .125);
        var limits = new Limits(work, inputBytes, 1 << 24, 1 << 22, 1 << 20, 1024, 1 << 22,
            1024, 2048, 1 << 22, 1 << 20, 1 << 18, 64, 1 << 20, 1 << 20, 1 << 18, 4);
        return new GroundRequest(new Revision(1, 1), new Revision(2, 1), 42, mesh,
            new Vec3(0, -10, 0), state(1, 0), state(7, 0), List.of(move), settings, limits);
    }

    private static State state(double x, double z) {
        return new State(new Vec3(x, .5, z), ZERO, OptionalLong.of(1), 0);
    }

    private static void require(boolean condition, String reason) {
        if (!condition) {
            throw new AssertionError(reason);
        }
    }

    static final class Host implements GroundHost {
        private final double bodyTop;
        private final long bodyId;
        private int samples;
        private int validations;
        private Status sampleStatus = Status.READY;
        private Runnable onValidate = () -> {};

        Host(double bodyTop) {
            this(bodyTop, 42);
        }

        Host(double bodyTop, long bodyId) {
            this.bodyTop = bodyTop;
            this.bodyId = bodyId;
        }

        @Override
        public Sample sample(int polygon, Vec3 worldPoint, long availableWork) {
            ++samples;
            return availableWork == 0 ? new Sample(Status.WORK_LIMIT, null, 0)
                : new Sample(sampleStatus, state(worldPoint.x(), worldPoint.z()), 1);
        }

        @Override
        public Validation validate(long body, Phase phase, Bounds bounds, long availableWork) {
            ++validations;
            require(body == bodyId && phase.model().identity() == 3
                && phase.contact() == Contact.CONTINUOUS_SUPPORT, "body/model round trip");
            require(bounds.minimum().y() >= .49 && bounds.maximum().y() <= .51, "support coverage");
            onValidate.run();
            if (availableWork == 0) {
                return new Validation(Status.WORK_LIMIT, 0);
            }
            boolean blocked = bounds.minimum().x() - .125 <= 4 && bounds.maximum().x() + .125 >= 4
                && bounds.maximum().y() + bodyTop >= 1.25;
            return new Validation(blocked ? Status.COLLISION : Status.READY, 1);
        }
    }
}
