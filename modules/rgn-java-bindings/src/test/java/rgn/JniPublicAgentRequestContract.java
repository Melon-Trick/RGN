// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Supplier;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.BoundAgentRequest;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.BoundStop;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.session.BoundSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementValidator;
import rgn.movement.MovementTrajectory;
import rgn.geometry.Bounds;
import rgn.movement.MovementPhase;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;

/** Public fluent request consumes the native context, immutable profiles and real world captures. */
public final class JniPublicAgentRequestContract {
    private static final long BYTES = 1048576, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), REQUEST = new Revision(17, 1),
                                  EXECUTION = new Revision(500, 1);
    private static final AgentPlanRequest.SessionRevisions REVISIONS =
        new AgentPlanRequest.SessionRevisions(new Revision(22, 1), new Revision(900, 1), REQUEST);
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    private static void expect(Status status, Runnable action) {
        try {
            action.run();
        } catch (PlanningException e) {
            require(e.report().status() == status, "expected " + status + ", got " + e.report());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    private static final class Validator implements MovementValidator.WithTrajectory {
        int calls;
        RuntimeException error;
        Runnable nested;
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds,
                                   MovementTrajectory trajectory, long work) {
            calls++;
            if (error != null)
                throw error;
            if (nested != null)
                nested.run();
            require(body == BODY &&
                        trajectory.sample(trajectory.duration() / 2).status() == Status.READY,
                    "actual physical body and borrowed trajectory");
            return new Validation(Status.READY, 1);
        }
    }
    private static AgentPlanRequest.World world(Validator validator) {
        return new AgentPlanRequest.World(WORLD, new Vec3(0, 0, 0), validator);
    }
    private static final class Fixture implements AutoCloseable {
        final NativeContext context =
            JniMovementSourceContract.context(new JniSessionContract.Host());
        final NativeProfile profile;
        final Validator validator = new Validator();
        final BoundAgentRequest request;
        Fixture(String repair) { this(repair, new AgentPlanRequest.Limits(BYTES, BYTES, BYTES)); }
        Fixture(String repair, AgentPlanRequest.Limits limits) {
            profile = repair == null ? JniMovementSourceContract.profile("rgn.astar")
                                     : JniMovementSourceContract.repairProfile(repair);
            request = BoundAgentRequest.create(context, BODY, limits)
                          .usingProfile(profile)
                          .in(world(validator));
            if (repair != null)
                request.planning(world(validator));
            request.from(JniMovementSourceContract.state(0))
                .goal(JniMovementSourceContract.state(2));
        }
        @Override
        public void close() {
            request.close();
            profile.close();
            context.close();
        }
    }
    private static void ready(NavigationSession session) {
        var report = session.report();
        for (int i = 0; report.plan().status() == Status.PLANNING && i < 32; ++i)
            report = session.advance(1024);
        require(report.plan().status() == Status.READY, "prepared public session " + report);
    }
    private static void composition() {
        try (var f = new Fixture(null); var plan = f.request.open(REQUEST, WORK)) {
            f.profile.close();
            f.context.close();
            f.request.close();
            JniPublicPlanContract.ready(plan);
            require(plan.report().phases() == 2 && f.validator.calls > 0,
                    "real plan and independent captures");
        }
        for (var strategy : new String[] {"rgn.lpastar", "rgn.dstarlite", "rgn.dstar"}) {
            try (var f = new Fixture(strategy);
                 var session = f.request.openSession(REVISIONS, WORK)) {
                f.profile.close();
                f.context.close();
                f.request.close();
                ready(session);
                require(session.report().plan().phases() == 2, "real repair session " + strategy);
                var path = new NavigationSession.PathStep[3];
                require(session.copyPathSteps(path, BYTES).status() == Status.READY &&
                            path[2].action().orElseThrow() == 0,
                        "opaque incoming action zero");
            }
        }
    }
    private static void contracts() {
        try (var f = new Fixture(null)) {
            require(f.request.stopSetupReport().isEmpty(), "no invented setup result");
            var observed =
                new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0)).current;
            f.request.afterStop(Optional.empty(), observed, Optional.empty(),
                                new NavigationStop.SetupLimits(1, 0));
            require(f.request.stopSetupReport().orElseThrow().status() == Status.READY,
                    "setter report is not physical admission");
            try {
                try (var plan = f.request.open(REQUEST, WORK)) {
                    require(plan.report().status() != Status.READY, "missing proof cannot prepare");
                }
            } catch (PlanningException e) {
                require(e.report().status() != Status.READY, "missing proof refuses");
            }
        }
        try (var f = new Fixture(null);
             var source = new JniPublicProfileContract.Fixture(null, false, false)) {
            var observed =
                new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0)).current;
            var connector = new NativeAgentRequest.ProfileConnector(source.profile, "missing", 1);
            expect(Status.UNSUPPORTED,
                   ()
                       -> f.request.afterStopWithProfile(
                           Optional.empty(), observed, Optional.of(connector),
                           new NavigationStop.SetupLimits(WORK, 4096)));
            require(f.request.stopSetupReport().orElseThrow().status() == Status.UNSUPPORTED,
                    "native refused setup retained");
            try (var plan = f.request.open(REQUEST, WORK)) {
                JniPublicPlanContract.ready(plan);
            }
        }
    }
    private static void ownership() throws Exception {
        try (var f = new Fixture(null)) {
            var error = new AtomicReference<Throwable>();
            var t = new Thread(() -> {
                try {
                    f.request.goal(JniMovementSourceContract.state(1));
                } catch (Throwable e) {
                    error.set(e);
                }
            });
            t.start();
            t.join();
            require(error.get() instanceof PlanningException e &&
                        e.report().status() == Status.WRONG_THREAD,
                    "wrong thread");
            f.validator.nested = ()
                -> expect(Status.REENTRANT,
                          () -> f.request.goal(JniMovementSourceContract.state(1)));
            try (var plan = f.request.open(REQUEST, WORK)) {
                JniPublicPlanContract.ready(plan);
            }
            f.validator.nested = null;
            var marker = new RuntimeException("host marker");
            f.validator.error = marker;
            try (var plan = f.request.open(REQUEST, WORK)) {
                try {
                    JniPublicPlanContract.ready(plan);
                    throw new AssertionError("host failure lost");
                } catch (PlanningException e) {
                    require(e.getCause() == marker, "first host cause preserved");
                }
            } catch (PlanningException e) {
                require(e.getCause() == marker, "first host cause at open");
            }
        }
    }
    private static void resources() {
        var host = new NavigationContextContract.Host();
        try (var context = NavigationContextContract.context(true, host, NavigationContextContract.LIMITS);
             var profile = NavigationContextContract.profile(true);
             var request = context.agent(42, new AgentPlanRequest.Limits(BYTES, 0, 0))) {
            var world = NavigationContextContract.world(true, host);
            request.usingProfile(profile).in(world)
                .from(NavigationContextContract.initial(true)).goal(NavigationContextContract.terminal(true));
            resource(Status.MEMORY_LIMIT, () -> {
                try (var plan = request.open(REQUEST, WORK)) {
                    return plan.advance(1024).status();
                }
            });
            request.planning(world);
            resource(Status.MEMORY_LIMIT, () -> {
                try (var session = request.openSession(REVISIONS, WORK)) {
                    return session.advance(1024).plan().status();
                }
            });
        }
        try (var context = JniMovementSourceContract.context(new JniSessionContract.Host());
             var exact = BoundAgentRequest.create(
                 context, BODY,
                 new AgentPlanRequest.Limits(NativeAgentRequest.controls().stateBytes(), BYTES,
                                             BYTES))) {
            exact.from(JniMovementSourceContract.state(0));
        }
        try (var context = JniMovementSourceContract.context(new JniSessionContract.Host());
             var limited = BoundAgentRequest.create(
                 context, BODY,
                 new AgentPlanRequest.Limits(NativeAgentRequest.controls().stateBytes() - 1, BYTES,
                                             BYTES))) {
            expect(Status.MEMORY_LIMIT, () -> limited.from(JniMovementSourceContract.state(0)));
        }
        try (var f = new Fixture(null, new AgentPlanRequest.Limits(BYTES, 0, BYTES))) {
            resource(Status.MEMORY_LIMIT, () -> {
                try (var plan = f.request.open(REQUEST, WORK)) {
                    var report = plan.report();
                    return report.status() == Status.PLANNING ? plan.advance(1024).status()
                                                              : report.status();
                }
            });
        }
        try (var f = new Fixture("rgn.lpastar", new AgentPlanRequest.Limits(BYTES, BYTES, 0))) {
            resource(Status.MEMORY_LIMIT, () -> {
                try (var session = f.request.openSession(REVISIONS, WORK)) {
                    var report = session.report();
                    return report.plan().status() == Status.PLANNING
                        ? session.advance(1024).plan().status()
                        : report.plan().status();
                }
            });
        }
        try (var f = new Fixture(null);
             var source = new JniPublicProfileContract.Fixture(null, false, false)) {
            var observed =
                new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0)).current;
            var connector =
                new NativeAgentRequest.ProfileConnector(source.profile, "move\u0000é", 1);
            f.request.afterStopWithProfile(Optional.empty(), observed, Optional.of(connector),
                                           new NavigationStop.SetupLimits(WORK, 4096));
            var baseline = f.request.stopSetupReport().orElseThrow();
            f.request.afterStopWithProfile(Optional.empty(), observed, Optional.of(connector),
                                           new NavigationStop.SetupLimits(baseline.work(), 4096));
            expect(Status.WORK_LIMIT,
                   ()
                       -> f.request.afterStopWithProfile(
                           Optional.empty(), observed, Optional.of(connector),
                           new NavigationStop.SetupLimits(baseline.work() - 1, 4096)));
            require(f.request.stopSetupReport().orElseThrow().status() == Status.WORK_LIMIT,
                    "last native refusal report");
            try (var exact = new Fixture(
                     null, new AgentPlanRequest.Limits(baseline.wireBytes(), BYTES, BYTES))) {
                exact.request.afterStopWithProfile(Optional.empty(), observed,
                                                   Optional.of(connector),
                                                   new NavigationStop.SetupLimits(WORK, 4096));
            }
            try (var smaller = new Fixture(
                     null, new AgentPlanRequest.Limits(baseline.wireBytes() - 1, BYTES, BYTES))) {
                expect(Status.MEMORY_LIMIT,
                       ()
                           -> smaller.request.afterStopWithProfile(
                               Optional.empty(), observed, Optional.of(connector),
                               new NavigationStop.SetupLimits(WORK, 4096)));
                try (var plan = smaller.request.open(REQUEST, WORK)) {
                    JniPublicPlanContract.ready(plan);
                }
            }
            System.out.println("Stop setup: work=" + baseline.work() +
                               ", inputBytes=" + baseline.wireBytes());
        }
        require(new AgentPlanRequest.Limits(BYTES).maximumPlanBytes() == Long.MAX_VALUE,
                "legacy aggregate cap remains explicit");
        aggregateCaps();
    }
    private static void aggregateCaps() {
        long planPeak, sessionPeak;
        try (var f = new Fixture(null); var plan = f.request.open(REQUEST, WORK)) {
            JniPublicPlanContract.ready(plan);
            planPeak = BoundPlan.nativeValue(plan).report().peakBytes();
        }
        try (var f = new Fixture(null, new AgentPlanRequest.Limits(BYTES, planPeak, BYTES));
             var plan = f.request.open(REQUEST, WORK)) {
            JniPublicPlanContract.ready(plan);
        }
        try (var f = new Fixture(null, new AgentPlanRequest.Limits(BYTES, planPeak - 1, BYTES))) {
            resource(Status.MEMORY_LIMIT, () -> {
                try (var plan = f.request.open(REQUEST, WORK)) {
                    var report = plan.report();
                    for (int i = 0; report.status() == Status.PLANNING && i < 32; ++i)
                        report = plan.advance(1024);
                    return report.status();
                }
            });
        }
        try (var f = new Fixture("rgn.lpastar");
             var session = f.request.openSession(REVISIONS, WORK)) {
            ready(session);
            sessionPeak = BoundSession.nativeValue(session).report().peakBytes();
        }
        try (var f =
                 new Fixture("rgn.lpastar", new AgentPlanRequest.Limits(BYTES, BYTES, sessionPeak));
             var session = f.request.openSession(REVISIONS, WORK)) {
            ready(session);
        }
        try (var f = new Fixture("rgn.lpastar",
                                 new AgentPlanRequest.Limits(BYTES, BYTES, sessionPeak - 1))) {
            resource(Status.MEMORY_LIMIT, () -> {
                try (var session = f.request.openSession(REVISIONS, WORK)) {
                    var report = session.report();
                    for (int i = 0; report.plan().status() == Status.PLANNING && i < 32; ++i)
                        report = session.advance(1024);
                    return report.plan().status();
                }
            });
        }
        System.out.println("Request native peaks: plan=" + planPeak + ", session=" + sessionPeak);
    }
    private static void resource(Status expected, Supplier<Status> operation) {
        Status actual;
        try {
            actual = operation.get();
        } catch (PlanningException error) {
            actual = error.report().status();
        }
        require(actual == expected, "resource report " + actual);
    }
    private static void consumers() {
        try (var f = new Fixture(null); var plan = f.request.open(REQUEST, WORK)) {
            JniPublicPlanContract.ready(plan);
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            driver.acceptRetarget = true;
            var execution = plan.admit(EXECUTION);
            f.request.close();
            f.context.close();
            f.profile.close();
            JniPublicPlanContract.journey(execution, driver);
            require(driver.current.state().position().x() == 2, "physical arrival");
        }
        try (var stopped = new JniStopRecoveryContract.Stopped("rgn.lpastar");
             var model = new JniPublicProfileContract.Fixture(null, false, false);
             var request = BoundAgentRequest
                               .create(stopped.fixture.context, BODY,
                                       new AgentPlanRequest.Limits(BYTES, BYTES, BYTES))
                               .usingProfile(stopped.fixture.profile)
                               .in(world(new Validator()))
                               .planning(world(new Validator()))
                               .from(JniMovementSourceContract.state(0))
                               .goal(JniMovementSourceContract.state(2));
             var proof = BoundStop.capture(stopped.session, new NavigationStop.Limits(BYTES, BYTES))
                             .orElseThrow()) {
            request.afterStopWithProfile(Optional.of(proof), stopped.observed,
                                         Optional.of(new NativeAgentRequest.ProfileConnector(
                                             model.profile, "move\u0000é", 1)),
                                         new NavigationStop.SetupLimits(WORK, 4096));
            proof.close();
            model.profile.close();
            try (var session = request.openSession(
                     new AgentPlanRequest.SessionRevisions(
                         new Revision(22, 1), new Revision(901, 1), new Revision(17, 2)),
                     WORK)) {
                ready(session);
                require(session.admit(new Revision(501, 1), WORK).committed(),
                        "new authority after real stop");
                request.close();
                JniPublicPlanContract.journey(session.execution(), stopped.driver);
                require(stopped.driver.current.state().position().x() == 2,
                        "resumed physical arrival");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI public agent request " + args[1] + ": OK");
    }
}
