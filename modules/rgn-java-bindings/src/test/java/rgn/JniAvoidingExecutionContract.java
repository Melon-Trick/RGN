// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Optional;
import java.util.List;
import rgn.coordination.PermitProtection;
import rgn.geometry.Vec3;
import rgn.coordination.PhaseCoordination;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.avoidance.Contingency;
import rgn.navigation.configuration.NavigationSections;
import java.util.concurrent.atomic.AtomicReference;
import java.util.concurrent.CountDownLatch;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.support.Revision;
import rgn.support.Status;

/** One real command path for each native authority; host effects still require receipts. */
public final class JniAvoidingExecutionContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Revision EXECUTION = new Revision(500, 1);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    static final class Fixture implements AutoCloseable {
        final JniCoordinatedContract.Fixture peers;
        final ExecutionDriver driver;
        final NativeExecution.Owner owner;
        final AutoCloseable parent;
        final JniFollowingContract.World world;
        final boolean admitted;
        final Status admissionStatus;
        boolean closed;
        Fixture(int kind) { this(kind, WORK); }
        Fixture(int kind, long grant) { this(kind, grant, new Vec3(10, 0, 0)); }
        Fixture(int kind, long grant, Vec3 peerPosition) {
            var local = JniSteeringExecutionContract.driver(false).current;
            driver = kind < 2 ? new ExecutionDriver(local.body(), local.source(),
                                                    JniMovementSourceContract.state(0))
                              : JniSteeringExecutionContract.driver(false);
            driver.acceptRetarget = true;
            peers = new JniCoordinatedContract.Fixture(driver, peerPosition);
            if (kind < 2) {
                world = new JniFollowingContract.World();
                var context = JniMovementSourceContract.context(new JniFollowingContract.Host());
                var profile = JniFollowingContract.profile(
                    "rgn.seek", true, Optional.empty(),
                    Optional.of(new NavigationSections.Avoidance(
                        new Revision(99, 1), new OrientedFollowing.Avoidance(0, 8, 8))));
                var request = context.agent(local.body(), BYTES)
                                  .request()
                                  .orElseThrow()
                                  .usingProfile(profile)
                                  .in(world)
                                  .from(JniMovementSourceContract.state(0))
                                  .goal(JniMovementSourceContract.state(3));
                NativeFollowing.Result result;
                if (kind == 0) {
                    var plan =
                        request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES))
                            .plan()
                            .orElseThrow();
                    for (int i = 0; plan.report().status() == Status.PLANNING && i < 32; ++i)
                        plan.advance(1024);
                    var guide = plan.sequence().orElseThrow().revision();
                    result = plan.follow(
                        peers.registry, EXECUTION,
                        new NativeFollowing.Input(guide, new Revision(700, 1), new Revision(701, 1),
                                                  List.of(0L), List.of(), Optional.empty()),
                        new NativeFollowing.PreparationLimits(WORK, BYTES, BYTES));
                    owner = plan;
                } else {
                    request.planning(new JniSessionContract.World());
                    var session = request
                                      .openSession(new NativeSession.Revisions(new Revision(22, 1),
                                                                               new Revision(900, 1),
                                                                               new Revision(17, 1)),
                                                   new NativeSession.Limits(WORK, BYTES, BYTES))
                                      .session()
                                      .orElseThrow();
                    JniExecutionContract.ready(session);
                    var guide = session.sequence().orElseThrow().revision();
                    result = session.follow(
                        peers.registry, EXECUTION,
                        new NativeFollowing.Input(guide, new Revision(700, 1), new Revision(701, 1),
                                                  List.of(0L), List.of(), Optional.empty()),
                        new NativeFollowing.Limits(grant, BYTES, BYTES, BYTES));
                    owner = session;
                }
                admitted = result.admission().committed();
                admissionStatus = result.admission().status();
                if (grant == WORK)
                    require(admitted && admissionStatus == Status.READY,
                            "real following policy admitted " + result);
                parent = () -> {
                    owner.close();
                    request.close();
                    profile.close();
                    context.close();
                };
            } else {
                world = null;
                owner = JniSteeringExecutionContract.owner(peers.build(peers.input(0)));
                parent = owner;
                admitted = true;
                admissionStatus = Status.READY;
            }
        }
        NativeAvoidance.Independent independent() {
            return new NativeAvoidance.Independent(peers.population, 0, true, Optional.empty());
        }
        NativeAvoidance.Coordinated coordinated() { return peers.input(0); }
        NativeAvoidance.Coordinated limited(long count, long bytes) {
            var input = coordinated();
            return new NativeAvoidance.Coordinated(
                input.population(), input.selfIndex(), input.selfHullCoversPhase(),
                input.velocityPlane(), input.commitments(), input.permit(),
                new NativeAvoidance.Limits(count, 8, bytes, BYTES));
        }
        NativeExecution.Result ready(NativeExecution.Attempt result) {
            require(result.status() == Status.READY && result.outcome().failure().isEmpty(),
                    "proposal conversion " + result);
            return result.outcome();
        }
        void apply(NativeExecution.Result result) {
            var command = JniExecutionContract.command(result);
            owner.acknowledge(JniExecutionContract.apply(owner, driver, command));
        }
        @Override
        public void close() throws Exception {
            if (!closed && owner.execution().execution().isPresent()) {
                var state = JniExecutionContract.snapshot(owner.execution());
                if (state.authority() != Authority.FREE)
                    JniExecutionContract.stop(owner, driver);
            }
            parent.close();
            peers.close();
        }
    }
    private static final PhaseCoordination.Limits CONVERSION =
        new PhaseCoordination.Limits(WORK, BYTES, BYTES);
    private static NativeAvoidance.Coordinated applied(Fixture fixture,
                                                       NativeAvoidance.EngagementSource source) {
        var input = fixture.coordinated();
        return new NativeAvoidance.Coordinated(
            input.population(), input.selfIndex(), input.selfHullCoversPhase(),
            input.velocityPlane(),
            List.of(
                new NativeAvoidance.Commitment(1, source, 0, Optional.empty(), Optional.empty())),
            input.permit(), input.limits());
    }
    private static void appliedComposition() throws Exception {
        for (int kind = 0; kind < 2; ++kind) {
            try (var f = new Fixture(kind)) {
                var input = applied(f, f.peers.peer);
                f.peers.engagement.close();
                var converted = f.owner.propose(f.driver.current, .25, input, CONVERSION);
                require(converted.conversionWork() > 0 && converted.conversionPeakBytes() > 0,
                        "actual conversion counters, independent of the closed snapshot");
                require(f.driver.effects == 0, "conversion never applies the command");
                f.apply(f.ready(converted));
                JniExecutionContract.stop(f.owner, f.driver);
            }
        }
    }
    private static void appliedContracts() throws Exception {
        try (var f = new Fixture(1)) {
            var foreign = new NativeAvoidance.EngagementSource() {};
            expect(IllegalArgumentException.class,
                   () -> f.owner.propose(f.driver.current, .25, applied(f, foreign), CONVERSION));
            expect(IllegalStateException.class,
                   () -> f.owner.propose(f.driver.current, .25, applied(f, f.owner), CONVERSION));
            var input = applied(f, f.peers.peer);
            // The permit still names the first receipt. Its actual owner has advanced.
            var command =
                JniExecutionContract.command(f.peers.peer.propose(f.peers.peerDriver.current, .25));
            var before = f.owner.execution();
            var unresolved = f.owner.propose(f.driver.current, .25, input, CONVERSION);
            require(unresolved.status() == Status.STALE &&
                        unresolved.outcome().command().isEmpty() &&
                        f.owner.execution().equals(before),
                    "peer pending receipt cannot grant a coordinated phase or debit physics");
            f.peers.peer.acknowledge(
                JniExecutionContract.apply(f.peers.peer, f.peers.peerDriver, command));
            var result = f.owner.propose(f.driver.current, .25, input, CONVERSION);
            require(result.outcome().command().isEmpty() && f.driver.effects == 0,
                    "actual owner state cannot be replaced by an old snapshot/permit");
            var stopped = JniExecutionContract.snapshot(f.owner.execution());
            require(stopped.authority() == Authority.FREE, "stale permit never acquires authority");
        }
    }
    private static void appliedOwnership() throws Exception {
        try (var f = new Fixture(1)) {
            var input = applied(f, f.peers.peer);
            var error = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        f.owner.propose(f.driver.current, .25, input, CONVERSION);
                    } catch (Throwable failed) {
                        error.set(failed);
                    }
                })
                .join();
            require(error.get() instanceof WrongThreadException,
                    "actual owner and conversion are owner-thread");
            require(f.driver.effects == 0, "wrong thread has no effects");
            f.apply(f.ready(f.owner.propose(f.driver.current, .25, input, CONVERSION)));
        }
        try (var f = new Fixture(1); var retired = new Fixture(0)) {
            retired.parent.close();
            retired.closed = true;
            expect(IllegalStateException.class,
                   ()
                       -> f.owner.propose(f.driver.current, .25, applied(f, retired.owner),
                                          CONVERSION));
            require(f.driver.effects == 0, "closed actual peer has no effects");
        }
        var foreign = new AtomicReference<NativeExecution.Owner>();
        var failure = new AtomicReference<Throwable>();
        var ready = new CountDownLatch(1);
        var release = new CountDownLatch(1);
        var worker = Thread.ofVirtual().start(() -> {
            try (var source = new JniCoordinatedContract.Fixture()) {
                foreign.set(source.peer);
                ready.countDown();
                release.await();
            } catch (Throwable error) {
                failure.set(error);
                ready.countDown();
            }
        });
        try (var f = new Fixture(1)) {
            ready.await();
            require(failure.get() == null && foreign.get() != null, "actual foreign-thread peer");
            expect(WrongThreadException.class,
                   ()
                       -> f.owner.propose(f.driver.current, .25, applied(f, foreign.get()),
                                          CONVERSION));
        } finally {
            release.countDown();
            worker.join();
        }
        require(failure.get() == null, "foreign peer is retired by its original owner thread");
    }
    private static void conversionResources() throws Exception {
        long conversionWork, conversionBytes, physicalWork;
        try (var f = new Fixture(1)) {
            var nominal =
                f.owner.propose(f.driver.current, .25, applied(f, f.peers.peer), CONVERSION);
            conversionWork = nominal.conversionWork();
            conversionBytes = nominal.conversionPeakBytes();
            physicalWork = JniExecutionContract.snapshot(f.ready(nominal)).work();
            require(conversionWork > 0 && conversionBytes > 0 && physicalWork > 0,
                    "measured conversion and physical grants");
            f.apply(nominal.outcome());
        }
        try (var f = new Fixture(1)) {
            var legacy = f.owner.propose(f.driver.current, .25, applied(f, f.peers.peer));
            require(legacy.conversionWork() == conversionWork &&
                        legacy.conversionPeakBytes() == conversionBytes,
                    "legacy metrics exclude the subsequent physical work");
            require(
                JniExecutionContract.snapshot(f.ready(legacy)).work() ==
                    physicalWork + conversionWork,
                "explicit conversion grant removes only the conversion debit from physical work");
            f.apply(legacy.outcome());
        }
        System.out.println("Explicit conversion: work=" + conversionWork +
                           ", peak=" + conversionBytes + ", physical grant=" + physicalWork);
        for (int limit = 0; limit < 4; ++limit) {
            try (var f = new Fixture(1)) {
                var before = f.owner.execution();
                var caps = switch (limit) {
                    case 0 -> new PhaseCoordination.Limits(conversionWork - 1, BYTES, BYTES);
                    case 1 ->
                        new PhaseCoordination.Limits(conversionWork, conversionBytes - 1, BYTES);
                    case 2 -> new PhaseCoordination.Limits(conversionWork, conversionBytes, 0);
                    default -> new PhaseCoordination.Limits(conversionWork, conversionBytes, BYTES);
                };
                var result = f.owner.propose(f.driver.current, .25, applied(f, f.peers.peer), caps);
                if (limit < 3) {
                    require(result.status() ==
                                    (limit == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                                result.outcome().command().isEmpty() && f.driver.effects == 0,
                            "conversion cap refuses before command: " + result);
                    require(f.owner.execution().equals(before),
                            "conversion refusal does not debit the physical grant");
                    require(result.conversionWork() <= caps.work() &&
                                result.conversionPeakBytes() <= caps.maximumBytes(),
                            "refused conversion counters stay under the supplied grant");
                    if (limit == 0)
                        require(result.conversionWork() > 0 && result.conversionPeakBytes() > 0,
                                "visited conversion work/memory are retained on refusal");
                } else {
                    require(result.conversionWork() == conversionWork &&
                                result.conversionPeakBytes() == conversionBytes,
                            "exact measured conversion caps");
                    f.apply(f.ready(result));
                }
            }
        }
        for (long physical : new long[] {physicalWork - 1, physicalWork}) {
            try (var f = new Fixture(1, physical)) {
                if (!f.admitted) {
                    require(physical < physicalWork && f.admissionStatus == Status.WORK_LIMIT,
                            "physical admission preserves its own grant");
                    continue;
                }
                var result =
                    f.owner.propose(f.driver.current, .25, applied(f, f.peers.peer), CONVERSION);
                require(result.conversionWork() == conversionWork,
                        "conversion cannot replenish the physical grant");
                if (physical == physicalWork)
                    f.apply(f.ready(result));
                else
                    require(result.outcome().command().isEmpty(),
                            "one physical credit short still refuses");
            }
        }
    }
    private static void appliedConsumers() throws Exception {
        try (var f = new Fixture(0)) {
            var input = applied(f, f.peers.peer);
            var first = f.owner.propose(f.driver.current, .25, input, CONVERSION);
            f.apply(f.ready(first));
            var pending = JniExecutionContract.command(
                f.owner.propose(f.driver.current, .25, f.independent()).outcome());
            require(pending.sequence() > 1 && f.driver.effects == 1,
                    "same authority continues after a converted permit");
            f.owner.acknowledge(JniExecutionContract.apply(f.owner, f.driver, pending));
            JniExecutionContract.stop(f.owner, f.driver);
        }
    }
    private static void composition() throws Exception {
        appliedComposition();
        for (int kind = 0; kind < 3; ++kind) {
            try (var f = new Fixture(kind)) {
                var initial = f.driver.current;
                var first = f.ready(f.owner.propose(initial, .25, f.coordinated()));
                if (kind == 2) {
                    require(first.command().isEmpty() &&
                                JniExecutionContract.snapshot(first).detail() ==
                                    MovementStatus.UNSUPPORTED &&
                                f.driver.effects == 0,
                            "native direct-phase capability restriction preserved");
                    continue;
                }
                require(f.driver.effects == 0 &&
                            JniExecutionContract.snapshot(first).authority() == Authority.UNKNOWN,
                        "proposal never applies effects " + kind + " " + first);
                f.apply(first);
                var second = f.ready(f.owner.propose(f.driver.current, .25, f.independent()));
                f.apply(second);
                var finalState = JniExecutionContract.stop(f.owner, f.driver);
                require(finalState.phase() == Phase.INTERRUPTED &&
                            finalState.authority() == Authority.FREE,
                        "same actual authority confirms the requested stop " + kind);
            }
        }
    }
    private static void contracts() throws Exception {
        appliedContracts();
        for (int kind = 0; kind < 3; ++kind) {
            try (var f = new Fixture(kind)) {
                var before = f.owner.execution();
                var refused = f.owner.propose(f.driver.current, .25, f.limited(0, BYTES));
                require(refused.status() == Status.MEMORY_LIMIT &&
                            refused.outcome().command().isEmpty() &&
                            f.owner.execution().equals(before) && f.driver.effects == 0,
                        "conversion refusal preserves frontier " + kind);
                var stale = f.coordinated();
                f.peers.engagement.close();
                expect(IllegalStateException.class,
                       () -> f.owner.propose(f.driver.current, .25, stale));
                var prior = JniExecutionContract.snapshot(before);
                var after = JniExecutionContract.snapshot(f.owner.execution());
                require(after.phase() == prior.phase() && after.authority() == prior.authority() &&
                            after.pendingSequence().equals(prior.pendingSequence()) &&
                            after.elapsed() == prior.elapsed() && after.work() >= prior.work(),
                        "closed peer keeps authority/pending; visited input work is not refunded");
            }
        }
        var fake = (NativeExecution.Owner)Proxy.newProxyInstance(
            NativeExecution.Owner.class.getClassLoader(),
            new Class<?>[] {NativeExecution.Owner.class},
            (proxy, method,
             arguments) -> InvocationHandler.invokeDefault(proxy, method, arguments));
        try (var f = new Fixture(1)) {
            expect(IllegalArgumentException.class,
                   () -> fake.propose(f.driver.current, .25, f.independent()));
            expect(NullPointerException.class, () -> f.owner.propose(null, .25, f.independent()));
        }
        try (var f = new JniSessionContract.Fixture("rgn.lpastar");
             var peers = new JniCoordinatedContract.Fixture()) {
            var session = f.open();
            var result = session.propose(peers.self.current, .25, peers.input(0));
            require(result.status() == Status.ABSENT && result.outcome().execution().isEmpty(),
                    "no fabricated authority before admission");
        }
    }
    private static void ownership() throws Exception {
        appliedOwnership();
        for (int kind = 0; kind < 2; ++kind) {
            try (var f = new Fixture(kind)) {
                var cause = new IllegalArgumentException("proposal world callback");
                f.world.error = cause;
                var result = f.owner.propose(f.driver.current, .25, f.independent());
                require(result.outcome().failure().orElseThrow() == cause &&
                            result.outcome().command().isEmpty() && f.driver.effects == 0,
                        "enclosing result owns the original callback cause");
                f.world.error = null;
            }
        }
        for (int kind = 0; kind < 3; ++kind) {
            try (var f = new Fixture(kind)) {
                var error = new AtomicReference<Throwable>();
                var thread = Thread.ofVirtual().start(() -> {
                    try {
                        f.owner.propose(f.driver.current, .25, f.independent());
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                });
                thread.join();
                require(error.get() instanceof WrongThreadException,
                        "actual Java owner thread checked");
                var ordinary = f.coordinated();
                var values = ordinary.commitments();
                var visited = new int[1];
                var callbacks = new AbstractList<NativeAvoidance.Commitment>() {
                    @Override
                    public int size() {
                        return values.size();
                    }
                    @Override
                    public NativeAvoidance.Commitment get(int index) {
                        visited[0]++;
                        expect(IllegalStateException.class, f.owner::close);
                        expect(IllegalStateException.class,
                               () -> f.owner.propose(f.driver.current, .25));
                        return values.get(index);
                    }
                };
                var input = new NativeAvoidance.Coordinated(
                    ordinary.population(), ordinary.selfIndex(), true, Optional.empty(), callbacks,
                    ordinary.permit(), ordinary.limits());
                var result = f.ready(f.owner.propose(f.driver.current, .25, input));
                require(visited[0] == 1, "one bounded synchronous list borrow");
                if (kind < 2) {
                    f.apply(result);
                    JniExecutionContract.stop(f.owner, f.driver);
                } else
                    require(result.command().isEmpty() &&
                                JniExecutionContract.snapshot(result).detail() ==
                                    MovementStatus.UNSUPPORTED,
                            "direct phase cannot acquire a following policy via an argument");
                f.owner.close();
                f.closed = true;
                expect(IllegalStateException.class,
                       () -> f.owner.propose(f.driver.current, .25, f.independent()));
            }
        }
    }
    private static void resources() throws Exception {
        conversionResources();
        long needed;
        try (var f = new Fixture(1)) {
            var result = f.ready(f.owner.propose(f.driver.current, .25, f.coordinated()));
            needed = JniExecutionContract.snapshot(result).work();
            require(needed > 0, "conversion is debited to the retained execution grant");
            f.apply(result);
            JniExecutionContract.stop(f.owner, f.driver);
        }
        for (long grant : new long[] {0, needed - 1, needed}) {
            try (var f = new Fixture(1, grant)) {
                if (!f.admitted) {
                    require(f.admissionStatus == Status.WORK_LIMIT && grant < needed &&
                                f.driver.effects == 0,
                            "insufficient setup work cannot invent admission");
                    require(f.owner.propose(f.driver.current, .25, f.coordinated()).status() ==
                                Status.ABSENT,
                            "proposal never adds a fresh grant to an unadmitted owner");
                    continue;
                }
                var result = f.owner.propose(f.driver.current, .25, f.coordinated());
                if (grant < needed) {
                    require(result.outcome().command().isEmpty() && f.driver.effects == 0,
                            "insufficient execution work cannot publish a command " + result);
                    require(result.status() == Status.WORK_LIMIT ||
                                JniExecutionContract.snapshot(result.outcome()).detail() ==
                                    MovementStatus.WORK_LIMIT,
                            "work limit remains explicit");
                    var repeated = f.owner.propose(f.driver.current, .25, f.coordinated());
                    require(repeated.outcome().command().isEmpty(), "retry cannot renew the grant");
                } else {
                    require(result.status() == Status.READY &&
                                result.outcome().command().isPresent(),
                            "exact work boundary");
                    // No effect has occurred: explicitly decline the outstanding BEGIN.
                    var command = result.outcome().command().orElseThrow();
                    var declined = f.owner.acknowledge(new NativeExecution.Receipt(
                        command.execution(), command.sequence(), Disposition.DECLINED,
                        Issue.DECLINED, MovementStatus.READY, MovementRefusal.NONE,
                        Optional.of(f.driver.current), command.regionalRevision(),
                        command.regionalContinuation(), command.coordination(),
                        command.steeringBoundary()));
                    require(JniExecutionContract.snapshot(declined).authority() == Authority.FREE &&
                                f.owner.pending().command().isEmpty(),
                            "real unchanged observation confirms the declined effect");
                }
            }
        }
        try (var f = new Fixture(1)) {
            var result = f.owner.propose(f.driver.current, .25, f.limited(8, 0));
            require(result.status() == Status.MEMORY_LIMIT && result.outcome().command().isEmpty(),
                    "fixed input metadata is bounded");
        }
    }
    private static void consumers() throws Exception {
        appliedConsumers();
        for (int kind = 0; kind < 2; ++kind) {
            try (var f = new Fixture(kind)) {
                var first = f.ready(f.owner.propose(f.driver.current, .25, f.independent()));
                var command = first.command().orElseThrow();
                var actual = JniExecutionContract.apply(f.owner, f.driver, command);
                f.owner.acknowledge(new NativeExecution.Receipt(
                    command.execution(), command.sequence(), Disposition.UNKNOWN,
                    Issue.OUTCOME_UNKNOWN, MovementStatus.READY, MovementRefusal.NONE,
                    Optional.empty(), command.regionalRevision(), command.regionalContinuation(),
                    command.coordination(), command.steeringBoundary()));
                var repeated = f.ready(f.owner.propose(f.driver.current, .25, f.coordinated()));
                require(repeated.command().isEmpty() &&
                            f.owner.pending().command().orElseThrow().equals(command) &&
                            f.driver.effects == 1,
                        "fresh inputs cannot replay an unknown effect");
                expect(IllegalStateException.class, f.owner::close);
                f.owner.acknowledge(actual);
                JniExecutionContract.stop(f.owner, f.driver);
            }
        }
    }
    private static final Revision BRANCH = new Revision(901, 2), WINDOW = new Revision(902, 2);
    private static final PhaseCoordination.Limits ALTERNATIVES =
        new PhaseCoordination.Limits(WORK, BYTES, BYTES, 2, BYTES);

    private static Fixture contingencyFixture(int kind) {
        return new Fixture(kind, WORK, new Vec3(2, 0, 1.5));
    }

    private static PhaseCoordination.Permit permit(Fixture fixture, Contingency choice,
                                                   Revision revision,
                                                   PhaseCoordination.Limits limits) {
        var header = fixture.coordinated().permit().orElseThrow();
        var applied = header.peers().getFirst();
        var peer = new PhaseCoordination.Peer(
            BoundExecution.view(fixture.peers.peer), applied.execution(), 1, applied.body(),
            applied.observationVersion(), applied.receiptSequence(), applied.trackingError(),
            Optional.of(new PhaseCoordination.Alternative(revision, choice)));
        return new PhaseCoordination.Permit(header.revision(), header.population(), header.frame(),
                                            header.body(), header.observationVersion(),
                                            header.sampledAt(), header.duration(), List.of(peer),
                                            limits);
    }

    private static Contingency.Window window(Fixture fixture) {
        return new Contingency.Window(WINDOW,
                                      List.of(fixture.peers.branch(0, 1, BRANCH),
                                              fixture.peers.branch(.5, 1, new Revision(903, 2))));
    }

    private static MovementExecution.CoordinatedProposal
    propose(Fixture fixture, MovementExecution owner, PhaseCoordination.Permit permit) {
        return owner.proposeCoordinated(fixture.driver.current, .25, fixture.peers.population, 0,
                                        true, null, permit);
    }

    private static void refusesAlternative(Fixture fixture, PhaseCoordination.Permit permit,
                                           Status status, Throwable cause) {
        var owner = BoundExecution.view(fixture.owner);
        try {
            var proposal = propose(fixture, owner, permit).proposal();
            require(cause == null && proposal.command().isEmpty() &&
                        proposal.report().movement() == status,
                    "Expected " + status + ", got " + proposal.report());
        } catch (ExecutionException failure) {
            require(failure.status() == status && failure.getCause() == cause,
                    "Expected " + status + ", got " + failure.status());
        }
        require(fixture.driver.effects == 0 && fixture.owner.pending().command().isEmpty(),
                "Refusal precedes any command or host effect");
    }

    private static void contingencyProposals() throws Exception {
        for (int kind = 0; kind < 2; ++kind) {
            try (var fixture = contingencyFixture(kind)) {
                var owner = BoundExecution.view(fixture.owner);
                var choice = kind == 0 ? fixture.peers.branch(0, 1, BRANCH) : window(fixture);
                var permit = permit(fixture, choice, kind == 0 ? BRANCH : WINDOW, ALTERNATIVES);
                // The public permit reads the applied authority, even without the old snapshot.
                fixture.peers.engagement.close();
                var result = propose(fixture, owner, permit);
                var command = result.proposal().command().orElseThrow(
                    ()
                        -> new AssertionError("Coordinated proposal failed: " + result +
                                              ", calls " + fixture.peers.source.calls));
                require(result.conversionWork() == 2 + kind && result.conversionPeakBytes() > 0 &&
                            command.coordination().orElseThrow().equals(permit.revision()) &&
                            fixture.peers.source.calls > 0 && fixture.driver.effects == 0,
                        "Alternative for owner " + kind + ", conversion " +
                            result.conversionWork() + ", callbacks " + fixture.peers.source.calls);
                try (var protection = PermitProtection.open(permit.revision().identity(), BYTES)) {
                    require(protection.offer(permit, fixture.driver.current).status() ==
                                Status.READY,
                            "Offer the permit metadata");
                    require(
                        protection.commit(owner, command, fixture.driver.current, WORK).status() ==
                            Status.READY,
                        "Protect the actual pending begin");
                    fixture.apply(fixture.owner.pending());
                    require(protection.revoke(permit.revision()).state() ==
                                PermitProtection.State.RETIRING,
                            "Revoke waits for the physical settlement");
                    for (int index = 0;
                         index < 16 && protection.read().protectedUntil().isPresent(); ++index) {
                        var advance = owner.proposeAvoiding(fixture.driver.current, .25,
                                                            fixture.peers.population, 0, true);
                        var next = advance.command().orElseThrow(
                            ()
                                -> new AssertionError("Admitted phase did not continue: " +
                                                      advance.report()));
                        var receipt =
                            fixture.driver.apply(next, ExecutionDriver.references(owner, next));
                        if (next.phaseFinal()) {
                            var observed = receipt.observation().orElseThrow();
                            var endpoint = new Observation(
                                observed.body(), observed.source(), observed.version(),
                                observed.time(), observed.state(), Optional.of(next.execution()));
                            require(
                                protection.complete(owner, next, endpoint, 1e-6, 1e-6).status() ==
                                    Status.READY,
                                "Final observed advance releases registration");
                        }
                        owner.acknowledge(receipt);
                    }
                    require(protection.read().state() == PermitProtection.State.IDLE &&
                                fixture.driver.effects > 1,
                            "Applied receipts settle the protected phase");
                }
            }
        }
    }

    private static void contingencyRefusals() throws Exception {
        try (var fixture = contingencyFixture(0)) {
            var branch = fixture.peers.branch(0, 1, BRANCH);
            refusesAlternative(fixture, permit(fixture, branch, WINDOW, ALTERNATIVES), Status.STALE,
                               null);
            require(fixture.peers.source.calls == 0, "Wrong revision refused before bounds");
        }
        try (var fixture = contingencyFixture(0)) {
            var branch = fixture.peers.branch(0, 1, BRANCH);
            var info = branch.description();
            var stale = new Contingency.Branch(
                new Contingency.Description(BRANCH, info.observation(), info.receiptSequence() + 1,
                                            0, 1),
                branch.source());
            refusesAlternative(fixture, permit(fixture, stale, BRANCH, ALTERNATIVES), Status.STALE,
                               null);
            require(fixture.peers.source.calls == 0, "Stale receipt refused before bounds");
        }
        try (var fixture = contingencyFixture(0)) {
            var branch = fixture.peers.branch(0, 1, BRANCH);
            var other = fixture.peers.branch(.5, 1, new Revision(903, 2));
            var reversed = new Contingency.Window(WINDOW, List.of(other, branch));
            refusesAlternative(fixture, permit(fixture, reversed, WINDOW, ALTERNATIVES),
                               Status.INVALID, null);
            require(fixture.peers.source.calls == 0, "Metadata refusals precede bounds callbacks");
        }
        try (var fixture = contingencyFixture(0)) {
            var branch = fixture.peers.branch(0, 1, BRANCH);
            fixture.peers.source.overlap = true;
            refusesAlternative(fixture, permit(fixture, branch, BRANCH, ALTERNATIVES),
                               Status.UNSUPPORTED, null);
            require(fixture.peers.source.calls > 0,
                    "An unsafe envelope reaches the native verifier");
        }
    }

    private static void contingencyResources() throws Exception {
        try (var fixture = contingencyFixture(0)) {
            var unvisited = new Contingency.Window(WINDOW, new AbstractList<>() {
                @Override
                public int size() {
                    return 2;
                }
                @Override
                public Contingency.Branch get(int index) {
                    throw new AssertionError("Window preflight must run before reading branches");
                }
            });
            for (var limits : List.of(new PhaseCoordination.Limits(WORK, BYTES, BYTES, 1, BYTES),
                                      new PhaseCoordination.Limits(WORK, BYTES, 112 + 64, 2, BYTES),
                                      new PhaseCoordination.Limits(WORK, 0, BYTES, 2, BYTES))) {
                refusesAlternative(fixture, permit(fixture, unvisited, WINDOW, limits),
                                   Status.MEMORY_LIMIT, null);
            }
            var branch = fixture.peers.branch(0, 1, BRANCH);
            var shortWork = new PhaseCoordination.Limits(1, BYTES, BYTES, 2, BYTES);
            refusesAlternative(fixture, permit(fixture, branch, BRANCH, shortWork),
                               Status.WORK_LIMIT, null);
            var noCallback = new PhaseCoordination.Limits(WORK, BYTES, BYTES, 2, 0);
            refusesAlternative(fixture, permit(fixture, branch, BRANCH, noCallback),
                               Status.MEMORY_LIMIT, null);
            require(fixture.peers.source.calls == 0, "No callback dispatched without its quota");
        }
        try (var fixture = contingencyFixture(0)) {
            var exact = new PhaseCoordination.Limits(3, BYTES, BYTES, 2, BYTES);
            var result = propose(fixture, BoundExecution.view(fixture.owner),
                                 permit(fixture, window(fixture), WINDOW, exact));
            require(result.conversionWork() == 3 && result.proposal().command().isPresent(),
                    "One peer and two branches consume exactly three conversion credits: " +
                        result);
            fixture.apply(fixture.owner.pending());
        }
    }

    private static void contingencyScopes() throws Exception {
        try (var fixture = contingencyFixture(0)) {
            var error = new IllegalArgumentException("Host bounds failure");
            var permit = permit(fixture, fixture.peers.branch(0, 1, BRANCH), BRANCH, ALTERNATIVES);
            fixture.peers.source.error = error;
            refusesAlternative(fixture, permit, Status.CALLBACK_FAILURE, error);
            expect(IllegalStateException.class, fixture.peers.source.borrowed::remainingWork);
        }
        try (var fixture = contingencyFixture(0)) {
            var permit = permit(fixture, fixture.peers.branch(0, 1, BRANCH), BRANCH, ALTERNATIVES);
            var result = propose(fixture, BoundExecution.view(fixture.owner), permit);
            require(result.proposal().command().isPresent() &&
                        !fixture.peers.source.memory.scope().isAlive(),
                    "Callback scratch expires before the command is published: " + result);
            expect(IllegalStateException.class, fixture.peers.source.borrowed::remainingWork);
            fixture.apply(fixture.owner.pending());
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
        case "contingencyProposals" -> contingencyProposals();
        case "contingencyRefusals" -> contingencyRefusals();
        case "contingencyResources" -> contingencyResources();
        case "contingencyScopes" -> contingencyScopes();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI avoiding execution " + category + " passed");
    }
}
