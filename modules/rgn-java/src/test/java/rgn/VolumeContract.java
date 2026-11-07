// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.GroundHost.Validation;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Report;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.EndpointSupport;
import rgn.GroundRequest.Metric;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Strategy;
import rgn.GroundRequest.Vec3;

public final class VolumeContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 VELOCITY = new Vec3(.25, 0, 0);
    private static final State START = new State(new Vec3(2, 4, 4), VELOCITY, OptionalLong.empty(), 11);
    private static final State GOAL = new State(new Vec3(14, 4, 4), VELOCITY, OptionalLong.empty(), 11);
    private static final Revision MODEL = new Revision(3, 1);

    private VolumeContract() {}

    public static void main(String[] args) throws Exception {
        var planner = VolumePlanner.load(Path.of(args[0]));
        journey(planner, false);
        journey(planner, true);
        failures(planner);
    }

    private static VolumeRequest fixture(long inputBytes, long volumeCells, State goal) {
        var motion = new GroundRequest.Move(MODEL, 100, 100, 100, 10, 100, 2, 1, 0, 0,
            Metric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN);
        var settings = new VolumeRequest.Settings(Strategy.A_STAR,
            new GroundSequenceRequest.Settings(1e-6, 1e-6, 1e-6, .125));
        var preparation = new GroundSequenceRequest.Limits(4_000_000, inputBytes, 1, 64,
            1 << 18, 1 << 18, 1 << 18, 1 << 16);
        var limits = new VolumeRequest.Limits(preparation, 1 << 20, 1 << 22, volumeCells,
            1 << 20, 1 << 20, 1024, 1024, 2048, 1 << 22, 1 << 20);
        var domain = new VolumeRequest.Domain(new Vec3(1_000_000, -1_000_000, 2_000_000),
            new Bounds(ZERO, new Vec3(16, 16, 16)), 3);
        return new VolumeRequest(new Revision(1, 1), new Revision(2, 1), 42, domain,
            new Vec3(0, -10, 0), START, goal, List.of(new VolumeRequest.Variant(ZERO, 11)),
            List.of(new VolumeRequest.Move(motion, 100)), settings, limits);
    }

    private static void journey(VolumePlanner planner, boolean detour) throws InterruptedException {
        var host = new Host();
        host.solid = detour;
        var plan = planner.open(fixture(1024, 1 << 20, GOAL), host);
        var classified = host.classifications;
        Report report;
        long validated;
        try (plan) {
            report = finish(plan);
            require(report.status() == Status.READY && report.work() <= 4_000_000, "bounded ready report");
            require(detour ? report.phases() > 1 : report.phases() == 1, "direct or multi-phase detour");
            require(classified > 0 && host.classifications == classified && host.validations > 0,
                "classifier ends at open and validator stays alive");
            var previous = START;
            for (long index = 0; index < report.phases(); index++) {
                var phase = plan.phase(index).orElseThrow();
                require(previous.equals(phase.initial()), "exact continuous phases");
                require(phase.model().equals(MODEL) && phase.duration() == 2 && phase.cost() == 2,
                    "phase preserves the declared model, cost and duration");
                previous = phase.terminal();
            }
            require(previous.equals(GOAL) && plan.phase(report.phases()).isEmpty(), "exact goal");
            var failure = new AtomicReference<Throwable>();
            var otherThread = new Thread(() -> {
                try {
                    plan.close();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            otherThread.start();
            otherThread.join();
            require(failure.get() instanceof WrongThreadException, "owner thread");
            validated = host.validations;
        }
        require(host.validations == validated && host.classifications == classified, "close without calls");
        try {
            plan.advance(1);
            throw new AssertionError("Closed Volume plan advanced");
        } catch (IllegalStateException expected) {
            require(host.validations == validated && host.classifications == classified, "closed without calls");
        }
        System.out.printf("volume detour=%d phases=%d cost=%.0f duration=%.0f work=%d%n",
            detour ? 1 : 0, report.phases(), report.cost(), report.duration(), report.work());
    }

    private static void failures(VolumePlanner planner) {
        var host = new Host();
        var input = fixture(1024, 1 << 20, GOAL);
        reject(planner, fixture(1, 1 << 20, GOAL), host, Status.MEMORY_LIMIT, null);
        var supported = new State(GOAL.position(), GOAL.velocity(), OptionalLong.of(1), GOAL.hostState());
        reject(planner, fixture(1024, 1 << 20, supported), host, Status.INVALID, null);
        require(host.classifications == 0, "quota and invalid anchor refused before querying host");

        host.solid = true;
        reject(planner, fixture(1024, 1, GOAL), host, Status.MEMORY_LIMIT, null);
        host.solid = false;
        host.unknown = true;
        reject(planner, input, host, Status.MISSING_DATA, null);
        host.unknown = false;
        host.classifyStatus = Status.STALE;
        reject(planner, input, host, Status.STALE, null);
        host.classifyStatus = Status.READY;
        host.overspend = true;
        reject(planner, input, host, Status.WORK_LIMIT, null);
        host.overspend = false;

        var marker = new IllegalStateException("classification failed");
        host.classifyFailure = marker;
        reject(planner, input, host, Status.CALLBACK_FAILURE, marker);
        host.classifyFailure = null;
        host.validateStatus = Status.STALE;
        reject(planner, input, host, Status.STALE, null);
        host.validateStatus = Status.READY;
        host.validateFailure = marker;
        reject(planner, input, host, Status.CALLBACK_FAILURE, marker);
    }

    private static void reject(VolumePlanner planner, VolumeRequest request, Host host,
                               Status status, Throwable cause) {
        try (var plan = planner.open(request, host)) {
            var report = finish(plan);
            require(cause == null && report.status() == status, "expected advance rejection " + status);
        } catch (PlanningException error) {
            require(error.report().status() == status && error.getCause() == cause,
                "expected rejection " + status + ", got " + error.report().status());
        }
    }

    private static Report finish(Plan plan) {
        var report = plan.report();
        for (int tick = 0; report.status() == Status.PLANNING && tick < 128; tick++) {
            report = plan.advance(32);
        }
        return report;
    }

    private static boolean intersects(Bounds bounds, double margin) {
        return bounds.minimum().x() <= 9 + margin && bounds.maximum().x() >= 7 - margin
            && bounds.minimum().y() <= 12 + margin && bounds.maximum().y() >= -margin
            && bounds.minimum().z() <= 12 + margin && bounds.maximum().z() >= -margin;
    }

    private static void require(boolean condition, String description) {
        if (!condition) {
            throw new AssertionError(description);
        }
    }

    private static final class Host implements VolumeHost {
        private boolean solid;
        private boolean unknown;
        private boolean overspend;
        private long classifications;
        private long validations;
        private Status classifyStatus = Status.READY;
        private Status validateStatus = Status.READY;
        private RuntimeException classifyFailure;
        private RuntimeException validateFailure;

        @Override
        public Classification classify(Bounds bounds, long availableWork) {
            classifications++;
            require(bounds.minimum().x() >= 0 && bounds.maximum().x() <= 16, "local classification");
            if (classifyFailure != null) {
                throw classifyFailure;
            }
            if (classifyStatus != Status.READY) {
                return new Classification(classifyStatus, null, 1);
            }
            Region region;
            if (unknown) {
                region = Region.UNKNOWN;
            } else if (!solid || !intersects(bounds, 0)) {
                region = Region.FREE;
            } else if (bounds.minimum().x() >= 7 && bounds.maximum().x() <= 9
                && bounds.maximum().y() <= 12 && bounds.maximum().z() <= 12) {
                region = Region.BLOCKED;
            } else {
                region = Region.MIXED;
            }
            return new Classification(Status.READY, region, overspend ? availableWork + 1 : 1);
        }

        @Override
        public Validation validate(long body, Phase phase, Bounds bounds, long availableWork) {
            validations++;
            require(body == 42 && phase.model().equals(MODEL), "validator gets actual body and model");
            require(phase.initial().support().isEmpty() && phase.terminal().support().isEmpty()
                && phase.initial().position().x() >= 0 && phase.terminal().position().x() <= 16,
                "validator sees free-space local states");
            if (validateFailure != null) {
                throw validateFailure;
            }
            if (availableWork == 0) {
                return new Validation(Status.WORK_LIMIT, 0);
            }
            if (validateStatus != Status.READY) {
                return new Validation(validateStatus, 1);
            }
            return new Validation(solid && intersects(bounds, .1) ? Status.COLLISION : Status.READY, 1);
        }
    }
}
