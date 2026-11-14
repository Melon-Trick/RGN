// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeAgentRequest.StopConnector;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.NativeStop;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.search.IncrementalQuery.Disposition;
import rgn.support.Revision;
import rgn.support.Status;

/** Actual stop -> planning -> fresh authority, and same-owner stopped reanchoring. */
public final class JniStopRecoveryContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42,
                              MID = Long.MIN_VALUE + 15, ACTION = Long.MIN_VALUE + 71;
    private static final Revision WORLD = new Revision(7, 2), NEXT = new Revision(501, 1);
    private static final NativeSession.Revisions REVISIONS =
        new NativeSession.Revisions(new Revision(22, 1), new Revision(901, 1), new Revision(17, 2));
    private static final NativeSession.Limits SESSION =
        new NativeSession.Limits(WORK, BYTES, BYTES);
    private static final NativeSession.MutationLimits MUTATION =
        new NativeSession.MutationLimits(WORK, BYTES);
    private static void require(boolean value, String detail) {
        if (!value)
            throw new AssertionError(detail);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static NativeModel model() {
        return (NativeModel)NativeModel
            .declared(new Revision(4, 1), JniModelOwnersContract.description(false), null,
                      new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
            .model()
            .orElseThrow();
    }
    static final class Stopped implements AutoCloseable {
        final JniSessionContract.Fixture fixture;
        final NativeSession session;
        final ExecutionDriver driver;
        final NativeStop proof;
        final Observation observed;
        Stopped(String strategy) { this(strategy, null); }
        Stopped(String strategy, NativeRegistries registries) {
            fixture = new JniSessionContract.Fixture(strategy, registries);
            session = fixture.open();
            JniExecutionContract.ready(session);
            JniExecutionContract.admit(session);
            driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            JniExecutionContract.begin(session, driver);
            var advance = JniExecutionContract.command(session.propose(driver.current, .25));
            JniExecutionContract.snapshot(
                session.acknowledge(JniExecutionContract.apply(session, driver, advance)));
            JniExecutionContract.stop(session, driver);
            proof = session.stopped(BYTES).stop().orElseThrow();
            observed = driver.current;
            require(observed.state().velocity().length() == 0 && observed.owner().isEmpty(),
                    "actual stopped host state");
        }
        NativeAgentRequest request() {
            return fixture.context.agent(BODY, BYTES)
                .request()
                .orElseThrow()
                .usingProfile(fixture.profile)
                .in(new JniSessionContract.World())
                .planning(new JniSessionContract.World())
                .from(JniMovementSourceContract.state(0))
                .goal(JniMovementSourceContract.state(2));
        }
        @Override
        public void close() {
            proof.close();
            fixture.close();
        }
    }
    private static NativeSession ready(NativeSession.Build result) {
        require(result.session().isPresent(), "open stopped request " + result);
        var session = result.session().orElseThrow();
        var report = JniSessionContract.finish(session);
        require(report.status() == Status.READY, "stopped plan ready " + report);
        return session;
    }
    private static void admit(NativeSession session) {
        var result = session.admit(NEXT, MUTATION);
        require(result.committed() && result.status() == Status.READY, "fresh admission " + result);
    }
    private static NativeSession.Report outcome(NativeSession.Build result) {
        if (result.session().isEmpty())
            return result.report();
        try (var session = result.session().orElseThrow()) {
            return JniSessionContract.finish(session);
        }
    }
    private static Observation changed(Observation value, long body, Revision world, long version,
                                       double time, State state, Optional<Revision> owner) {
        return new Observation(body, world, version, time, state, owner);
    }
    private static void composition() {
        try (var stopped = new Stopped("rgn.lpastar"); var connector = model();
             var request = stopped.request()) {
            request.afterStop(Optional.of(stopped.proof), stopped.observed,
                              Optional.of(new StopConnector(connector, 1)));
            stopped.proof.close();
            connector.close();
            stopped.fixture.close();
            try (var session = ready(request.openSession(REVISIONS, SESSION))) {
                require(
                    session.sequence().orElseThrow().initial().equals(stopped.observed.state()) &&
                        session.sequence().orElseThrow().phases() == 3 &&
                        session.report().snapshot().orElseThrow().stopConnectorCost().isPresent(),
                    "connector precedes canonical route");
                var sameIdentity = session.admit(new Revision(Long.MIN_VALUE + 500, 2), MUTATION);
                require(!sameIdentity.committed() && sameIdentity.status() == Status.INVALID,
                        "stopped execution identity cannot be recycled");
                admit(session);
                JniExecutionContract.finish(session, stopped.driver);
                require(
                    stopped.driver.current.state().position().subtract(new Vec3(2, 0, 0)).length() <
                        1e-6,
                    "fresh host journey from actual stop, not canonical snap");
            }
        }
        try (var stopped = new Stopped("rgn.lpastar"); var connector = model();
             var request = stopped.fixture.context.agent(BODY, BYTES)
                               .request()
                               .orElseThrow()
                               .usingProfile(stopped.fixture.profile)
                               .in(new JniSessionContract.World())
                               .from(JniMovementSourceContract.state(0))
                               .goal(JniMovementSourceContract.state(2))) {
            request.afterStop(Optional.of(stopped.proof), stopped.observed,
                              Optional.of(new StopConnector(connector, 1)));
            var opened =
                request.open(new Revision(17, 3), new NativePlan.Limits(WORK, BYTES, BYTES));
            require(opened.plan().isPresent(), "static stopped terminal " + opened);
            try (var plan = opened.plan().orElseThrow()) {
                stopped.proof.close();
                connector.close();
                request.close();
                stopped.fixture.close();
                require(
                    plan.advance(1024).status() == Status.READY &&
                        plan.sequence().orElseThrow().phases() == 3 &&
                        plan.sequence().orElseThrow().initial().equals(stopped.observed.state()),
                    "same static physical preparation");
                var admission = plan.admit(NEXT);
                require(admission.committed() && admission.status() == Status.READY,
                        "fresh static authority after original inputs retire");
                JniExecutionContract.finish(plan, stopped.driver);
                require(stopped.driver.current.state().position().equals(new Vec3(2, 0, 0)),
                        "static connector and route reach the goal after original roots retire");
            }
        }
    }
    private static void contracts() {
        try (var stopped = new Stopped("rgn.lpastar"); var connector = model()) {
            var observed = stopped.observed;
            var selected = Optional.of(new StopConnector(connector, 1));
            try (var request = stopped.request()) {
                var missing = outcome(request.afterStop(Optional.empty(), observed, selected)
                                          .openSession(REVISIONS, SESSION));
                require(missing.status() == Status.INVALID,
                        "missing proof never reconstructed " + missing);
            }
            for (var invalid :
                 List.of(changed(observed, BODY + 1, WORLD, observed.version(), observed.time(),
                                 observed.state(), Optional.empty()),
                         changed(observed, BODY, WORLD, observed.version() - 1, observed.time(),
                                 observed.state(), Optional.empty()),
                         changed(observed, BODY, WORLD, observed.version(), observed.time() + 1,
                                 observed.state(), Optional.empty()),
                         changed(observed, BODY, WORLD, observed.version() + 1, observed.time(),
                                 JniMovementSourceContract.state(0), Optional.empty()),
                         changed(observed, BODY, WORLD, observed.version() + 1, observed.time(),
                                 observed.state(), Optional.of(NEXT)),
                         changed(observed, BODY, new Revision(8, 3), observed.version() + 1,
                                 observed.time(), observed.state(), Optional.empty()))) {
                try (var request = stopped.request()) {
                    var report =
                        outcome(request.afterStop(Optional.of(stopped.proof), invalid, selected)
                                    .openSession(REVISIONS, SESSION));
                    require(report.status() ==
                                (invalid.body() == BODY ? Status.STALE : Status.INVALID),
                            "invalid observed stop refused " + report);
                }
            }
            try (var request = stopped.request()) {
                var noConnector = outcome(
                    request.afterStop(Optional.of(stopped.proof), observed, Optional.empty())
                        .openSession(REVISIONS, SESSION));
                require(noConnector.status() == Status.UNSUPPORTED,
                        "different canonical state requires connector " + noConnector);
            }
            try (var request = stopped.request()) {
                var invalid = outcome(request
                                          .afterStop(Optional.of(stopped.proof), observed,
                                                     Optional.of(new StopConnector(connector, 0)))
                                          .openSession(REVISIONS, SESSION));
                require(invalid.status() == Status.INVALID,
                        "invalid duration stays native refusal");
            }
            stopped.driver.revise();
            var fresh = stopped.driver.current;
            try (var request = stopped.request()) {
                request.in(new JniSessionContract.World(fresh.source(), false))
                    .planning(new JniSessionContract.World(fresh.source(), false));
                var stale =
                    outcome(request.afterStop(Optional.of(stopped.proof), fresh, Optional.empty())
                                .openSession(REVISIONS, SESSION));
                require(stale.status() == Status.STALE, "new epoch requires checked connector");
                request.afterStop(Optional.of(stopped.proof), fresh, selected);
                try (var session = ready(request.openSession(REVISIONS, SESSION))) {
                    admit(session);
                    JniExecutionContract.finish(session, stopped.driver);
                }
            }
        }
        try (var fixture = new JniSessionContract.Fixture("rgn.dstarlite")) {
            var session = fixture.open();
            JniExecutionContract.ready(session);
            JniExecutionContract.admit(session);
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            JniExecutionContract.begin(session, driver);
            var pending = JniExecutionContract.command(session.propose(driver.current, .25));
            var fakeStop =
                new Observation(BODY, WORLD, driver.current.version(), driver.current.time(),
                                driver.current.state(), Optional.empty());
            var refused = session.reanchorFromStop(
                new NativeSession.StoppedDeparture(fakeStop, 0, OptionalLong.of(ACTION)),
                new Revision(17, 2), MUTATION);
            require(!refused.committed() && refused.disposition() == Disposition.BUSY &&
                        session.pending().command().orElseThrow().equals(pending),
                    "unresolved authority cannot be replaced by observed data");
            JniExecutionContract.snapshot(
                session.acknowledge(JniExecutionContract.apply(session, driver, pending)));
            JniExecutionContract.stop(session, driver);
        }
        try (var stopped = new Stopped("rgn.lpastar")) {
            var before = stopped.session.report();
            var noConnector = stopped.session.reanchorFromStop(
                new NativeSession.StoppedDeparture(stopped.observed, 0, OptionalLong.empty()),
                new Revision(17, 2), MUTATION);
            require(!noConnector.committed() && noConnector.status() == Status.UNSUPPORTED,
                    "stopped canonical mismatch requires physical connector");
            var previous =
                changed(stopped.observed, BODY, WORLD, stopped.observed.version() - 1,
                        stopped.observed.time(), stopped.observed.state(), Optional.empty());
            var stale = stopped.session.reanchorFromStop(
                new NativeSession.StoppedDeparture(previous, 0, OptionalLong.of(ACTION)),
                new Revision(17, 2), MUTATION);
            require(!stale.committed() && stale.status() == Status.STALE &&
                        stale.current().work() == before.work(),
                    "stale same-session stop cannot renew grant");
            var refused = stopped.session.reanchorFromStop(
                new NativeSession.StoppedDeparture(stopped.observed, MID, OptionalLong.of(ACTION)),
                new Revision(17, 2), MUTATION);
            require(!refused.committed() && refused.disposition() == Disposition.REQUIRES_RESTART &&
                        refused.current().work() == before.work() &&
                        refused.current().snapshot().orElseThrow().initial() == 0,
                    "LPA moving start refused without new grant " + refused);
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static Optional<StopConnector> polluted() {
        return (Optional)Optional.of("not a connector");
    }
    private static void ownership() throws InterruptedException {
        try (var stopped = new Stopped("rgn.lpastar"); var connector = model();
             var request = stopped.request()) {
            request.afterStop(Optional.of(stopped.proof), stopped.observed,
                              Optional.of(new StopConnector(connector, 1)));
            expect(ClassCastException.class,
                   () -> request.afterStop(Optional.empty(), stopped.observed, polluted()));
            stopped.proof.close();
            connector.close();
            expect(IllegalStateException.class,
                   ()
                       -> request.afterStop(Optional.of(stopped.proof), stopped.observed,
                                            Optional.empty()));
            try (var session = ready(request.openSession(REVISIONS, SESSION))) {
                admit(session);
                JniExecutionContract.finish(session, stopped.driver);
            }
        }
        try (var stopped = new Stopped("rgn.lpastar"); var connector = model();
             var request = stopped.request()) {
            var wrongThread = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        request.afterStop(Optional.of(stopped.proof), stopped.observed,
                                          Optional.of(new StopConnector(connector, 1)));
                    } catch (Throwable error) {
                        wrongThread.set(error);
                    }
                })
                .join();
            require(wrongThread.get() instanceof WrongThreadException, "owner Thread preserved");
            var world = new JniSessionContract.World();
            var error = new IllegalStateException("stop connector physical validation");
            world.error = error;
            request.in(world).afterStop(Optional.of(stopped.proof), stopped.observed,
                                        Optional.of(new StopConnector(connector, 1)));
            var failed = outcome(request.openSession(REVISIONS, SESSION));
            require(failed.status() == Status.CALLBACK_FAILURE &&
                        failed.failure().orElseThrow() == error,
                    "original connector callback cause " + failed);
            world.error = null;
            try (var session = ready(request.openSession(REVISIONS, SESSION))) {
                admit(session);
                JniExecutionContract.finish(session, stopped.driver);
            }
            require(failed.failure().orElseThrow() == error,
                    "earlier failure survives successful reuse");
        }
    }
    private static void resources() {
        try (var stopped = new Stopped("rgn.lpastar"); var connector = model();
             var request = stopped.request()) {
            request.afterStop(Optional.of(stopped.proof), stopped.observed,
                              Optional.of(new StopConnector(connector, 1)));
            var noWork =
                outcome(request.openSession(REVISIONS, new NativeSession.Limits(0, BYTES, BYTES)));
            require(noWork.status() == Status.WORK_LIMIT,
                    "terminal owns stop preparation grant " + noWork);
            var noMemory =
                outcome(request.openSession(REVISIONS, new NativeSession.Limits(WORK, 0, BYTES)));
            require(noMemory.status() == Status.MEMORY_LIMIT,
                    "connector/source preparation under aggregate cap " + noMemory);
            try (var session = ready(request.openSession(REVISIONS, SESSION))) {
                admit(session);
                JniExecutionContract.finish(session, stopped.driver);
            }
        }
        try (var stopped = new Stopped("rgn.lpastar")) {
            var departure =
                new NativeSession.StoppedDeparture(stopped.observed, 0, OptionalLong.of(ACTION));
            var before = stopped.session.report();
            var cap = stopped.session.reanchorFromStop(
                departure, new Revision(17, 2),
                new NativeSession.MutationLimits(WORK,
                                                 NativeSession.controls().reanchorBytes() - 1));
            require(!cap.committed() && cap.status() == Status.MEMORY_LIMIT &&
                        cap.current().work() == before.work(),
                    "reanchor control preflight");
            var empty = stopped.session.reanchorFromStop(
                departure, new Revision(17, 2), new NativeSession.MutationLimits(0, BYTES));
            require(!empty.committed() && empty.status() == Status.WORK_LIMIT &&
                        empty.current().work() == before.work(),
                    "short grant preserves old episode");
            var accepted = stopped.session.reanchorFromStop(
                departure, new Revision(17, 2),
                new NativeSession.MutationLimits(WORK, NativeSession.controls().reanchorBytes()));
            require(accepted.committed(), "exact control cap " + accepted);
            JniExecutionContract.ready(stopped.session);
            admit(stopped.session);
            JniExecutionContract.finish(stopped.session, stopped.driver);
        }
    }
    private static void consumers() {
        exactStoppedAnchor();
        for (var strategy : List.of("rgn.dstarlite", "rgn.dstar")) {
            try (var stopped = new Stopped(strategy)) {
                var result = stopped.session.reanchorFromStop(
                    new NativeSession.StoppedDeparture(stopped.observed, MID,
                                                       OptionalLong.of(ACTION)),
                    new Revision(17, 2), MUTATION);
                require(result.committed(), "native moving stopped anchor " + strategy + result);
                JniExecutionContract.ready(stopped.session);
                require(stopped.session.report().snapshot().orElseThrow().initial() == MID &&
                            stopped.session.sequence().orElseThrow().initial().equals(
                                stopped.observed.state()),
                        "actual connector before moved canonical route");
                admit(stopped.session);
                JniExecutionContract.finish(stopped.session, stopped.driver);
            }
        }
        for (boolean ground : List.of(false, true)) {
            try (var mesh = JniGroundContract.imported();
                 var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow();
                 var context = ground ? NativeContext
                                            .ground(mesh, new JniGroundContract.Sampler(),
                                                    new NativeContext.GroundSetup(
                                                        new GroundSource(100, 1, 64, BYTES), BYTES),
                                                    registries,
                                                    new NativeContext.Limits(16, 16, 16, BYTES,
                                                                             BYTES, WORK, BYTES))
                                            .context()
                                            .orElseThrow()
                                      : JniContextContract.context();
                 var profile = JniSessionContract.generatedProfile(ground);
                 var request = context.agent(BODY, BYTES).request().orElseThrow()) {
                var velocity = new Vec3(1, 0, 0);
                var initial = ground ? new State(new Vec3(1, 0, 1), velocity, OptionalLong.of(1), 8)
                                     : JniMovementSourceContract.state(0);
                var goal = ground ? new State(new Vec3(3, 0, 3), velocity, OptionalLong.of(1), 8)
                                  : JniMovementSourceContract.state(2);
                request.usingProfile(profile)
                    .in(new JniSessionContract.World())
                    .planning(new JniSessionContract.World())
                    .from(initial)
                    .goal(goal);
                var driver = new ExecutionDriver(BODY, WORLD, initial);
                NativeStop proof;
                try (var session = ready(request.openSession(
                         new NativeSession.Revisions(new Revision(800, 1), new Revision(900, 1),
                                                     new Revision(17, 1)),
                         SESSION))) {
                    JniExecutionContract.admit(session);
                    JniExecutionContract.begin(session, driver);
                    JniExecutionContract.stop(session, driver);
                    proof = session.stopped(BYTES).stop().orElseThrow();
                }
                try (proof; var resumed = context.agent(BODY, BYTES)
                                              .request()
                                              .orElseThrow()
                                              .usingProfile(profile)
                                              .in(new JniSessionContract.World())
                                              .planning(new JniSessionContract.World())
                                              .goal(goal)) {
                    resumed.afterStop(Optional.of(proof), driver.current, Optional.empty());
                    try (var session = ready(resumed.openSession(
                             new NativeSession.Revisions(new Revision(800, 2), new Revision(901, 1),
                                                         new Revision(17, 2)),
                             SESSION))) {
                        require(
                            session.sequence().orElseThrow().initial().equals(
                                driver.current.state()) &&
                                session.report()
                                    .snapshot()
                                    .orElseThrow()
                                    .stopConnectorCost()
                                    .isEmpty(),
                            "new generated source anchors exact observed stop, no fabricated connector " +
                                ground);
                        admit(session);
                        JniExecutionContract.finish(session, driver);
                        require(
                            driver.current.state().position().subtract(goal.position()).length() <
                                1e-6,
                            "generated stop/resume journey " + ground);
                    }
                }
            }
        }
    }
    private static void exactStoppedAnchor() {
        try (var context = JniContextContract.context();
             var profile = JniSessionContract.generatedProfile(false);
             var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            var zero = new Vec3(0, 0, 0);
            var initial = new State(zero, zero, OptionalLong.empty(), 8);
            var terminal = new State(new Vec3(2, 0, 0), zero, OptionalLong.empty(), 8);
            request.usingProfile(profile)
                .in(new JniSessionContract.World())
                .planning(new JniSessionContract.World())
                .from(initial)
                .goal(terminal);
            try (var session = ready(request.openSession(
                     new NativeSession.Revisions(new Revision(800, 1), new Revision(900, 1),
                                                 new Revision(17, 1)),
                     SESSION))) {
                var driver = new ExecutionDriver(BODY, WORLD, initial);
                JniExecutionContract.admit(session);
                JniExecutionContract.begin(session, driver);
                JniExecutionContract.stop(session, driver);
                require(driver.current.state().equals(initial),
                        "actual stopped state equals the canonical initial state");
                long anchor = session.report().snapshot().orElseThrow().initial();
                var result =
                    session.reanchorFromStop(new NativeSession.StoppedDeparture(
                                                 driver.current, anchor, OptionalLong.empty()),
                                             new Revision(17, 2), MUTATION);
                require(result.committed(),
                        "native LPA refresh from exact stop, no connector " + result);
                JniExecutionContract.ready(session);
                require(
                    session.report().snapshot().orElseThrow().stopConnectorCost().isEmpty() &&
                        session.sequence().orElseThrow().initial().equals(driver.current.state()),
                    "exact-state refresh preserves physical start");
                admit(session);
                JniExecutionContract.finish(session, driver);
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
        System.out.println("JNI stopped recovery " + args[1] + " passed");
    }
}
