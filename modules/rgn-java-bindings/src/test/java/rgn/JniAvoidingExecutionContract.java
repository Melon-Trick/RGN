// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Optional;
import java.util.List;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.motion.following.OrientedFollowing;
import rgn.navigation.configuration.NavigationSections;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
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
    private static final class Fixture implements AutoCloseable {
        final JniCoordinatedContract.Fixture peers;
        final ExecutionDriver driver;
        final NativeExecution.Owner owner;
        final AutoCloseable parent;
        final JniFollowingContract.World world;
        final boolean admitted;
        final Status admissionStatus;
        boolean closed;
        Fixture(int kind) { this(kind, WORK); }
        Fixture(int kind, long grant) {
            var local = JniSteeringExecutionContract.driver(false).current;
            driver = kind < 2 ? new ExecutionDriver(local.body(), local.source(),
                                                    JniMovementSourceContract.state(0))
                              : JniSteeringExecutionContract.driver(false);
            driver.acceptRetarget = true;
            peers = new JniCoordinatedContract.Fixture(driver, new Vec3(10, 0, 0));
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
    private static void composition() throws Exception {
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
        System.out.println("JNI avoiding execution " + args[1] + " passed");
    }
}
