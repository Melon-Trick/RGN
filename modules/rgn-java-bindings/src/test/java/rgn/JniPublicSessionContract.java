// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.session.BoundSession;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementPhase;
import rgn.movement.State;
import rgn.geometry.Bounds;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.NavigationFrame;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;

/** Public session operations consume one real planning/execution owner, with actual host receipts. */
public final class JniPublicSessionContract {
    private static final long BYTES = 1048576, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), SOURCE = new Revision(22, 1),
                                  GRAPH = new Revision(900, 1), REQUEST = new Revision(17, 1),
                                  EXECUTION = new Revision(500, 1), FRAME = new Revision(99, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), X = new Vec3(1, 0, 0),
                              Y = new Vec3(0, 1, 0);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static final class Validator implements MovementValidator.WithTrajectory {
        int calls;
        RuntimeException error;
        Runnable nested;
        boolean blocked;
        MovementTrajectory borrowed;
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds,
                                   MovementTrajectory trajectory, long available) {
            calls++;
            if (error != null)
                throw error;
            if (nested != null)
                nested.run();
            borrowed = trajectory;
            require(body == BODY && bounds.minimum().y() == 0 && bounds.maximum().y() == 0,
                    "actual body/continuous bounds");
            require(trajectory.sample(trajectory.duration() / 2).status() == Status.READY,
                    "actual native query");
            return new Validation(blocked ? Status.COLLISION : Status.READY, 1);
        }
    }
    static final class Facing implements OrientedFollowing.Host {
        int observes, resolves, checks;
        @Override
        public OrientedFollowing.Observed observe(Observation observed, long available) {
            observes++;
            var epoch = new Steering.Epoch(FRAME, observed.time());
            return new OrientedFollowing.Observed(
                Status.READY,
                new OrientedFollowing.Snapshot(observed.body(), observed.source(),
                                               observed.version(),
                                               new Steering.FacingObservation(X, ZERO, epoch, Y),
                                               new Steering.Target(new Vec3(10, 0, 0), null),
                                               new Steering.Target(new Vec3(10, 0, 0), null),
                                               new Steering.Displacement(ZERO, 1, epoch)),
                2);
        }
        @Override
        public SteeringPhase.Endpoint resolve(SteeringPhase.Locomotion input, State guide,
                                              long available) {
            resolves++;
            require(input.facing().isPresent() &&
                        input.angularVelocity().orElseThrow().equals(ZERO),
                    "fixed oriented physical model");
            return new SteeringPhase.Endpoint(Status.READY, guide, 2);
        }
        @Override
        public SteeringPhase.Proof validate(SteeringPhase.Locomotion input, MovementPhase phase,
                                            SteeringPhase.Trajectory path, long available) {
            checks++;
            require(path.bounds(0, phase.duration()).value().orElseThrow().maximum().y() == 0,
                    "continuous oriented envelope");
            return new SteeringPhase.Proof(Status.READY, WORLD,
                                           SteeringPhase.Coverage.WHOLE_MOVEMENT, 1);
        }
    }
    private static final class Fixture implements AutoCloseable {
        final Validator validator = new Validator();
        final Facing facing = new Facing();
        final NativeContext context;
        final NativeProfile profile;
        final NativeAgentRequest request;
        final RequestWorld live, snapshot;
        final NativeSession raw;
        final BoundSession session;
        Fixture(String strategy) { this(strategy, null, false); }
        Fixture(String strategy, List<String> smoothing, boolean oriented) {
            context = JniMovementSourceContract.context(new JniSessionContract.Host());
            profile = oriented ? JniFollowingContract.profile("rgn.seek", true, Optional.empty())
                      : smoothing != null
                          ? JniMovementSourceContract.smoothingProfile(smoothing, true)
                          : JniMovementSourceContract.repairProfile(strategy);
            var binding = new OrientedFollowing.Binding(
                FRAME, facing,
                (r, t, w)
                    -> new OrientedFollowing.PoseSample(Status.READY, r.initial().hostState(), 1),
                BYTES);
            live = RequestWorld.create(new AgentPlanRequest.World(
                WORLD, ZERO, validator, oriented ? Optional.of(binding) : Optional.empty(),
                Optional.empty()));
            snapshot = RequestWorld.create(new AgentPlanRequest.World(WORLD, ZERO, validator));
            request = context.agent(BODY, BYTES)
                          .request()
                          .orElseThrow()
                          .usingProfile(profile)
                          .in(live)
                          .planning(snapshot)
                          .from(JniMovementSourceContract.state(0))
                          .goal(JniMovementSourceContract.state(2));
            raw = request
                      .openSession(new NativeSession.Revisions(SOURCE, GRAPH, REQUEST),
                                   new NativeSession.Limits(WORK, BYTES, BYTES))
                      .session()
                      .orElseThrow();
            session = BoundSession.adopt(raw, live, snapshot, 16);
        }
        void framed(boolean repairing) {
            var before = session.report();
            var paused = session.advanceFrame(new NavigationFrame.Limits(64, 0));
            require(paused.frame().stop() == NavigationFrame.Stop.TIME_LIMIT &&
                        paused.report().plan().status() == Status.PLANNING &&
                        paused.frame().workUsed() == before.plan().work(),
                    "pause episode");
            for (int step = 0; step < 64; ++step) {
                var slice = session.advanceFrame(new NavigationFrame.Limits(1, 1000000000));
                var frame = slice.frame();
                var active = repairing ? frame.repair() : frame.preparation();
                var idle = repairing ? frame.preparation() : frame.repair();
                var plan = slice.report().plan();
                var memory = frame.memory().orElseThrow();
                require(frame.steps() == 1 && frame.workLimit() == WORK &&
                            frame.workUsed() == plan.work() &&
                            frame.elapsedNanos() ==
                                active.elapsedNanos() + frame.validation().elapsedNanos() &&
                            active.credits() + frame.validation().credits() ==
                                plan.work() - before.plan().work() &&
                            idle.credits() == 0 && memory.limit() == BYTES &&
                            memory.resident() <= memory.peak() && memory.peak() <= memory.limit(),
                        "native session counters " + frame);
                if (frame.stop() == NavigationFrame.Stop.SETTLED) {
                    require(plan.status() == Status.READY && frame.validation().credits() > 0,
                            "final physical preparation");
                    return;
                }
                require(plan.status() == Status.PLANNING && session.phase(0).isEmpty(),
                        "hold publication");
                before = slice.report();
            }
            throw new AssertionError("Session did not settle");
        }
        void ready() {
            var report = session.report();
            for (int i = 0; report.plan().status() == Status.PLANNING && i < 32; ++i)
                report = session.advance(1024);
            require(report.plan().status() == Status.READY, "prepared session " + report);
        }
        @Override
        public void close() {
            session.close();
            request.close();
            profile.close();
            context.close();
        }
    }
    private static ExecutionDriver driver() {
        var value = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
        value.acceptRetarget = true;
        return value;
    }
    private static void journey(NavigationSession session, ExecutionDriver driver) {
        for (int i = 0; i < 128 && session.execution().report().phase() != Phase.COMPLETED; ++i) {
            var proposed = session.propose(driver.current, .25);
            require(proposed.command().isPresent(), "real command " + proposed);
            JniPublicPhaseContract.apply(session.execution(), driver,
                                         proposed.command().orElseThrow());
        }
        require(session.execution().report().phase() == Phase.COMPLETED &&
                    driver.current.owner().isEmpty(),
                "confirmed arrival");
    }
    private static NavigationSession.Change change(NavigationSession.Report current, long graph,
                                                   long request, long work, long bytes) {
        return new NavigationSession.Change(current.source(), current.graph(),
                                            new Revision(900, graph), new Revision(17, request),
                                            current.snapshotWorld(), work, bytes);
    }
    private static void composition() {
        for (var strategy : List.of("rgn.lpastar", "rgn.dstarlite", "rgn.dstar")) {
            try (var f = new Fixture(strategy)) {
                f.framed(false);
                f.request.close();
                f.profile.close();
                f.context.close();
                var s = f.session;
                require(s.report().plan().phases() == 2 && s.phase(0).isPresent() &&
                            s.smoothingRevision().isPresent(),
                        "public preparation facts");
                var states = new long[3];
                var copied = s.copyPath(states, BYTES);
                require(copied.status() == Status.READY && copied.states() == 3 && states[0] == 0 &&
                            states[2] == -1,
                        "exact unsigned path IDs");
                var steps = new NavigationSession.PathStep[3];
                require(s.copyPathSteps(steps, BYTES).status() == Status.READY &&
                            steps[0].action().isEmpty() && steps[2].action().orElseThrow() == 0,
                        "real incoming actions");
                require(s.sourceComposition().isEmpty() &&
                            s.copySourcePorts(new long[0], 0).status() == Status.READY &&
                            s.canonicalRange().isEmpty(),
                        "actual source capabilities");
                var before = s.report();
                var repaired = s.repair(change(before, 2, 2, WORK, BYTES),
                                        new long[] {0, Long.MIN_VALUE + 15, 0}, f.validator);
                require(repaired.committed() && repaired.status() == Status.READY &&
                            repaired.work() > 0 && repaired.session().episode() > before.episode(),
                        "atomic repair " + repaired);
                f.framed(true);
                require(s.admit(EXECUTION, WORK).committed(), "actual authority admission");
                var authority = s.execution();
                require(authority == s.execution() && s.report().plan().phases() == 2 &&
                            s.phase(0).isEmpty(),
                        "same authority and historical sequence facts");
                var driver = driver();
                journey(s, driver);
                require(driver.current.state().position().x() == 2, "actual goal");
            }
        }
    }
    private static void contracts() {
        for (boolean prepared : new boolean[] {false, true}) {
            try (var f = new Fixture("rgn.dstarlite")) {
                NavigationSession s = f.session;
                if (prepared)
                    f.ready();
                var before = s.report();
                int calls = f.validator.calls;
                var cancelled = s.cancel();
                require(cancelled.plan().status() == Status.CANCELLED &&
                            cancelled.plan().work() == before.plan().work() &&
                            cancelled.episode() == before.episode() &&
                            cancelled.graph().equals(before.graph()) &&
                            cancelled.request().equals(before.request()),
                        "cancellation keeps the planning stamp and consumed grant");
                require(s.cancel().equals(cancelled) && s.advance(32).equals(cancelled)
                            && f.validator.calls == calls,
                        "cancelled planning is terminal and consumes no more work");
                var terminal = s.advanceFrame(new NavigationFrame.Limits(32, 1000000000));
                require(terminal.report().equals(cancelled) && terminal.frame().steps() == 0 &&
                            terminal.frame().stop() == NavigationFrame.Stop.SETTLED &&
                            terminal.frame().workLimit() == WORK &&
                            terminal.frame().workUsed() == before.plan().work() &&
                            f.validator.calls == calls,
                        "cancelled frame preserves the last grant without validation");
                var states = new long[] {17, 19};
                require(s.copyPath(states, BYTES).status() == Status.CANCELLED &&
                            Arrays.equals(states, new long[] {17, 19}) &&
                            s.phase(0).isEmpty() && !s.admit(EXECUTION, WORK).committed(),
                        "cancelled proposal cannot be copied or admitted");
            }
        }
        try (var f = new Fixture("rgn.dstarlite")) {
            f.ready();
            var s = f.session;
            var before = s.report();
            var stale =
                new NavigationSession.Change(SOURCE, new Revision(900, 99), new Revision(900, 2),
                                             new Revision(17, 2), WORLD, WORK, BYTES);
            require(s.repair(stale, new long[] {0}, f.validator).status() == Status.STALE &&
                        s.report().episode() == before.episode(),
                    "stale graph unchanged");
            var other =
                new NavigationSession.Change(new Revision(23, 1), GRAPH, new Revision(900, 2),
                                             new Revision(17, 2), WORLD, WORK, BYTES);
            require(s.repair(other, new long[] {0}, f.validator).disposition() ==
                        NavigationSession.Disposition.RESTART_REQUIRED,
                    "identity needs restart");
            require(s.publishWorld(new Revision(8, 3)) == Status.STALE &&
                        s.publishWorld(WORLD) == Status.STALE &&
                        s.publishWorld(new Revision(0, 0)) == Status.INVALID,
                    "publication contract");
            var invalid = new NavigationSession.Departure(SOURCE, GRAPH, new Revision(17, 99),
                                                          new Revision(17, 2), 0, WORK);
            require(s.reanchor(invalid).status() == Status.STALE, "stale departure");
            var fresh = new NavigationSession.Departure(SOURCE, GRAPH, REQUEST, new Revision(17, 2),
                                                        Long.MIN_VALUE + 15, WORK);
            var reanchored = s.reanchor(fresh);
            require(reanchored.committed(), "D* moving departure " + reanchored);
            f.ready();
            var rev = s.smoothingRevision().orElseThrow();
            var input =
                new PlanSmoothing.Input(rev.sequence(), new Revision(700, 1), new Revision(701, 1),
                                        List.of(), List.of(), false, WORK, BYTES);
            require(s.smooth(rev.episode() + 1, input).status() == Status.STALE,
                    "exact smoothing episode");
        }
        try (var f = new Fixture("rgn.dstarlite")) {
            f.ready();
            var s = f.session;
            var next = new Revision(7, 3);
            require(s.publishWorld(next) == Status.READY && s.report().liveWorld().equals(next) &&
                        s.report().snapshotWorld().equals(WORLD),
                    "distinct live/snapshot publication");
            var repaired =
                s.repair(new NavigationSession.Change(SOURCE, GRAPH, new Revision(900, 2),
                                                      new Revision(17, 2), next, WORK, BYTES),
                         Long.MIN_VALUE + 15, new long[] {0}, f.validator);
            require(repaired.committed() && repaired.session().snapshotWorld().equals(next),
                    "atomic world/departure repair");
            f.ready();
            require(s.phase(0).orElseThrow().initial().position().x() == 1,
                    "canonical replacement departure");
        }
    }
    private static void ownership() throws Exception {
        try (var f = new Fixture("rgn.lpastar")) {
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    f.session.cancel();
                } catch (Throwable e) {
                    failure.set(e);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof PlanningException p &&
                        p.report().status() == Status.WRONG_THREAD,
                    "wrong thread diagnostic");
            f.validator.nested = () -> {
                try {
                    f.session.cancel();
                    throw new AssertionError("reentry");
                } catch (PlanningException e) {
                    require(e.report().status() == Status.REENTRANT, "reentrant");
                }
            };
            f.ready();
            var borrow = f.validator.borrowed;
            try {
                borrow.sample(0);
                throw new AssertionError("expired native borrow");
            } catch (IllegalStateException expected) {
            }
            require(f.session.admit(EXECUTION, WORK).committed(), "admit before close refusal");
            var driver = driver();
            JniPublicPhaseContract.apply(
                f.session.execution(), driver,
                f.session.propose(driver.current, .25).command().orElseThrow());
            try {
                f.session.close();
                throw new AssertionError("owned close");
            } catch (IllegalStateException expected) {
            }
            var advance = f.session.propose(driver.current, .25).command().orElseThrow();
            JniPublicPhaseContract.apply(f.session.execution(), driver, advance);
            var stop = f.session.requestInterruption();
            for (int i = 0; i < 32 && f.session.execution().report().authority() !=
                                          MovementExecution.Authority.FREE;
                 ++i) {
                var p = f.session.propose(driver.current, .25);
                if (p.command().isPresent())
                    JniPublicPhaseContract.apply(f.session.execution(), driver,
                                                 p.command().orElseThrow());
            }
            require(f.session.execution().report().authority() == MovementExecution.Authority.FREE,
                    "resolved interruption");
            var before = f.session.report();
            var departure = new NavigationSession.Departure(
                before.source(), before.graph(), before.request(), new Revision(17, 2), 0, WORK);
            var resumed = f.session.reanchorFromStop(new NavigationSession.StoppedDeparture(
                departure, driver.current, OptionalLong.of(Long.MIN_VALUE + 71)));
            require(resumed.committed(), "reanchor from actual confirmed stop " + resumed);
            f.ready();
            require(f.session.admit(new Revision(501, 1), WORK).committed(),
                    "new authority after stop");
            journey(f.session, driver);
        }
        cancelWhilePending();
        try (var f = new Fixture("rgn.lpastar")) {
            var cause = new IllegalArgumentException("public session host cause");
            f.validator.error = cause;
            try {
                f.ready();
                throw new AssertionError("host failure lost");
            } catch (PlanningException e) {
                require(e.getCause() == cause, "first cause identity");
            }
        }
    }
    private static void cancelWhilePending() {
        try (var f = new Fixture("rgn.lpastar")) {
            f.ready();
            require(f.session.admit(EXECUTION, WORK).committed(), "admit before cancellation");
            var driver = driver();
            JniPublicPhaseContract.apply(
                f.session.execution(), driver,
                f.session.propose(driver.current, .25).command().orElseThrow());
            var advance = f.session.propose(driver.current, .25).command().orElseThrow();
            f.session.acknowledge(new MovementExecution.Receipt(
                EXECUTION, advance.sequence(), MovementExecution.Disposition.UNKNOWN,
                MovementExecution.Issue.OUTCOME_UNKNOWN, Status.READY, Optional.empty()));
            var pending = f.session.execution().report();
            require(f.session.cancel().plan().status() == Status.CANCELLED,
                    "cancel only the planning episode");
            var after = f.session.execution().report();
            require(after.authority() == MovementExecution.Authority.UNKNOWN &&
                        after.pendingSequence() == advance.sequence() &&
                        after.work() == pending.work() && !after.interruptionRequested(),
                    "pending command and original execution grant survive cancellation");
            require(f.session.propose(driver.current, .25).command().isEmpty(),
                    "unknown effect cannot be resubmitted");
            JniPublicPhaseContract.apply(f.session.execution(), driver, advance);
            f.session.requestInterruption();
            JniPublicPhaseContract.apply(
                f.session.execution(), driver,
                f.session.propose(driver.current, .25).command().orElseThrow());
            require(f.session.execution().report().authority() == MovementExecution.Authority.FREE,
                    "resolved interruption after planning cancellation");
        }
    }
    private static void resources() {
        try (var f = new Fixture("rgn.lpastar")) {
            f.ready();
            var s = f.session;
            var before = s.report();
            var states = new long[] {71, 72, 73};
            var copy = s.copyPath(states, 0);
            require(copy.status() == Status.MEMORY_LIMIT &&
                        Arrays.equals(states, new long[] {71, 72, 73}),
                    "atomic refused path");
            var sent = new NavigationSession.PathStep(77, OptionalLong.empty());
            var steps = new NavigationSession.PathStep[] {sent, sent, sent};
            require(s.copyPathSteps(steps, 0).status() == Status.MEMORY_LIMIT &&
                        Arrays.stream(steps).allMatch(v -> v == sent),
                    "atomic refused actions");
            long exact = 3 * (Long.BYTES + NativeSession.pathStepBytes());
            require(s.copyPath(states, exact).status() == Status.READY,
                    "exact path transfer/scratch cap");
            Arrays.fill(states, 77);
            require(s.copyPath(states, exact - 1).status() == Status.MEMORY_LIMIT &&
                        Arrays.stream(states).allMatch(v -> v == 77),
                    "one byte short leaves path untouched");
            var work = s.repair(change(before, 2, 2, 0, BYTES), new long[] {0}, f.validator);
            require(work.status() == Status.WORK_LIMIT && !work.committed() &&
                        s.report().episode() == before.episode(),
                    "zero repair work");
            var bytes = s.repair(change(before, 2, 2, WORK, 0), new long[] {0}, f.validator);
            require(bytes.status() == Status.MEMORY_LIMIT && !bytes.committed(),
                    "zero input bytes");
            var accepted =
                s.repair(change(before, 2, 2, WORK, BYTES), new long[] {0, 0}, f.validator);
            require(accepted.committed() && accepted.work() > 0, "accepted work prefix");
            var raw = f.raw.report();
            require(raw.work() == accepted.work(),
                    "conversion prefix remains in retained native grant: " + raw.work() + "/" +
                        accepted.work());
            System.out.println("Public repair: consumed=" + accepted.work() +
                               ", retained=" + raw.work());
            f.ready();
            var spent =
                f.raw.admit(EXECUTION, new NativeSession.MutationLimits(
                                           WORK, NativeSession.controls().admissionBytes(), WORK));
            require(spent.committed() && spent.status() == Status.READY && spent.work() == WORK &&
                        spent.execution().orElseThrow().work() == WORK,
                    "admission cannot renew a fully consumed prefix " + spent);
        }
    }
    private static void consumers() {
        try (var f = new Fixture("rgn.lpastar", List.of("rgn.binding-host", "rgn.greedy-shortcut"),
                                 false)) {
            f.ready();
            var rev = f.session.smoothingRevision().orElseThrow();
            var input = JniSmoothingContract.input(f.raw.sequence().orElseThrow(), true, WORK,
                                                   BYTES, List.of());
            SmoothingPass.Strategy host = (pass, context) -> JniSmoothingContract.keep(pass);
            require(f.session.smooth(rev.episode(), input, host).committed(),
                    "public host smoothing");
        }
        try (var f = new Fixture("rgn.lpastar", null, true)) {
            f.ready();
            var s = f.session;
            var duplicate = new PathFollowing.Permissions(
                s.followingGuide().orElseThrow(), new Revision(700, 1), List.of(0L, 1L), List.of());
            require(!s.follow(new PathFollowing.Request(duplicate, new Revision(701, 1), EXECUTION,
                                                        BYTES, BYTES, WORK))
                         .committed(),
                    "two phases sharing one model are duplicate permissions");
            var permission = new PathFollowing.Permissions(
                s.followingGuide().orElseThrow(), new Revision(700, 1), List.of(0L), List.of());
            var admitted = s.follow(new PathFollowing.Request(permission, new Revision(701, 1),
                                                              EXECUTION, BYTES, BYTES, WORK));
            require(admitted.committed() && admitted.policy().isPresent(),
                    "oriented following admission " + admitted);
            journey(s, driver());
            require(f.facing.observes > 0 && f.facing.resolves > 0 && f.facing.checks > 0,
                    "public observation/endpoint/continuous proof");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI public session " + category + ": OK");
    }
}
