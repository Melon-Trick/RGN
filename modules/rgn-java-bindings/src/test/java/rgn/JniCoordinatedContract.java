// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.motion.avoidance.Contingency;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.NeighborSnapshot;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Host preserves the peer's actual nominal program through both receipts.
 * The permit DTO does not install a physical registration; that JNI owner is a separate lot. */
public final class JniCoordinatedContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, SELF = Long.MIN_VALUE + 42,
                              PEER = -9;
    private static final Revision WORLD = new Revision(7, 2), FRAME = new Revision(99, 1),
                                  POP = new Revision(700, 1), EXECUTION = new Revision(500, 1),
                                  PEER_EXECUTION = new Revision(501, 1),
                                  PERMIT = new Revision(900, 1), BRANCH = new Revision(901, 1),
                                  WINDOW = new Revision(902, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final NativeInputs.Limits INPUTS =
        new NativeInputs.Limits(16, 4096, BYTES, BYTES);
    private static final NativeAvoidance.Limits LIMITS =
        new NativeAvoidance.Limits(8, 8, BYTES, BYTES);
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
    private static Bounds envelope(Observation observation) {
        var p = observation.state().position();
        return new Bounds(new Vec3(p.x() - .3, p.y() - .3, p.z() - .3),
                          new Vec3(p.x() + .3, p.y() + .3, p.z() + .3));
    }
    private static NativePopulation population(Observation self, Observation peer,
                                               Revision revision) {
        var independent = new Observation(
            -10, WORLD, 1, self.time(),
            new State(new Vec3(20, 0, 0), ZERO, OptionalLong.empty(), 42), Optional.empty());
        var actors = List.of(
            new NeighborSnapshot.Actor(
                self, envelope(self), NeighborSnapshot.Knowledge.LINEAR_VELOCITY, Optional.empty()),
            new NeighborSnapshot.Actor(
                peer, envelope(peer), NeighborSnapshot.Knowledge.LINEAR_VELOCITY, Optional.empty()),
            new NeighborSnapshot.Actor(independent, envelope(independent),
                                       NeighborSnapshot.Knowledge.LINEAR_VELOCITY,
                                       Optional.empty()));
        var description = new NeighborSnapshot.Description(
            revision, FRAME, self.time(), self.time() + 2,
            Optional.of(new Bounds(new Vec3(-100, -100, -100), new Vec3(100, 100, 100))));
        try (var source =
                 NeighborSnapshot
                     .build(description, actors,
                            new NeighborSnapshot.Limits(WORK, BYTES, BYTES, 8, 2, BYTES, BYTES))
                     .snapshot()
                     .orElseThrow()) {
            var built = source.prepare(
                self.source(), new AvoidanceSnapshot.Separation(1, 1, 1, 0),
                new AvoidanceSnapshot.Projection(new Vec3(0, 0, 1), 1e-8, 1e-8, 1e-8), BYTES);
            return NativePopulation.nativeValue(built.snapshot().orElseThrow());
        }
    }
    static final class BoundsSource implements Contingency.Source {
        final Vec3 origin;
        int calls;
        QueryContext borrowed;
        MemorySegment memory;
        boolean overdraw, ignoredAllocation, overlap;
        RuntimeException error;
        Runnable nested;
        BoundsSource(Vec3 origin) { this.origin = origin; }
        @Override
        public Contingency.Result bounds(double begin, double end, QueryContext context) {
            require(begin >= 0 && end >= begin && end <= 1, "native closed bounds interval");
            calls++;
            borrowed = context;
            if (error != null)
                throw error;
            if (nested != null)
                nested.run();
            if (ignoredAllocation) {
                try {
                    context.allocate(BYTES * 2, 8);
                } catch (IllegalStateException expected) {
                    return null;
                }
                throw new AssertionError("Contingency scratch exceeded its cap");
            } else {
                require(context.consume(2), "same grant");
                memory = context.allocate(16, 8);
            }
            if (overdraw) {
                require(!context.consume(context.remainingWork() + 1),
                        "contingency grant exhausted");
                return null;
            }
            return new Contingency.Result(
                MovementStatus.READY,
                Optional.of(new Bounds(overlap ? ZERO : origin,
                                       new Vec3(origin.x() + 2, origin.y(), origin.z()))));
        }
    }
    static final class Fixture implements AutoCloseable {
        final NativeRegistry registry = JniSteeringExecutionContract.registry();
        final NativeModel model = JniSteeringExecutionContract.model();
        final NativeProfile plain = JniSteeringExecutionContract.profile(Optional.empty(), false);
        final NativeProfile avoiding = JniSteeringExecutionContract.profile(Optional.empty(), true);
        final ExecutionDriver self;
        final ExecutionDriver peerDriver;
        final NativeSteeringExecution peer;
        final NativeEngagement engagement;
        final NativePopulation population;
        final BoundsSource source;
        Fixture() { this(JniSteeringExecutionContract.driver(false)); }
        Fixture(ExecutionDriver self) { this(self, new Vec3(2, 0, 0)); }
        Fixture(ExecutionDriver self, Vec3 peerPosition) {
            this.self = self;
            source = new BoundsSource(peerPosition);
            peerDriver = new ExecutionDriver(
                PEER, WORLD, new State(peerPosition, ZERO, OptionalLong.empty(), 42));
            peer = JniSteeringExecutionContract.owner(NativeSteeringExecution.create(
                plain, registry, model, new JniSteeringExecutionContract.World(PEER),
                new NativeSteeringExecution.Attempt(
                    peerDriver.current, 2, PEER_EXECUTION, Optional.empty(),
                    JniSteeringExecutionContract.direct("rgn.seek", peerDriver.current)),
                new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS));
            JniExecutionContract.begin(peer, peerDriver);
            engagement = peer.engagement(BYTES).engagement().orElseThrow();
            require(engagement.inspect().observation().equals(peerDriver.current) &&
                        engagement.inspect().receiptSequence() > 0,
                    "actual applied receipt-backed engagement");
            population = population(self.current, peerDriver.current, POP);
        }
        Contingency.Branch branch(double offset, double coverage, Revision revision) {
            var info = engagement.inspect();
            return new Contingency.Branch(new Contingency.Description(revision, info.observation(),
                                                                      info.receiptSequence(),
                                                                      offset, coverage),
                                          source);
        }
        NativeAvoidance.Commitment commitment(Optional<Contingency.Branch> branch,
                                              Optional<Contingency.Window> window) {
            return new NativeAvoidance.Commitment(1, engagement, 0, branch, window);
        }
        NativeAvoidance.Permit permit(Optional<Revision> alternative) {
            var info = engagement.inspect();
            return JniCoordinatedContract.permit(self.current, info, POP, PERMIT, alternative);
        }
        NativeAvoidance.Coordinated input(List<NativeAvoidance.Commitment> commitments,
                                          Optional<NativeAvoidance.Permit> permit,
                                          NativeAvoidance.Limits limits) {
            return new NativeAvoidance.Coordinated(population, 0, true, Optional.empty(),
                                                   commitments, permit, limits);
        }
        NativeAvoidance.Coordinated input(int kind) {
            var branch = kind == 1 ? Optional.of(branch(0, 1, BRANCH))
                                   : Optional.<Contingency.Branch>empty();
            var window = kind == 2 ? Optional.of(new Contingency.Window(
                                         WINDOW, List.of(branch(0, 1, BRANCH),
                                                         branch(.5, 1, new Revision(903, 1)))))
                                   : Optional.<Contingency.Window>empty();
            return input(List.of(commitment(branch, window)),
                         Optional.of(permit(kind == 1   ? Optional.of(BRANCH)
                                            : kind == 2 ? Optional.of(WINDOW)
                                                        : Optional.empty())),
                         LIMITS);
        }
        NativeSteeringExecution.Build build(NativeAvoidance.Coordinated input) {
            return NativeSteeringExecution.create(
                avoiding, registry, model, new JniSteeringExecutionContract.World(),
                new NativeSteeringExecution.Attempt(
                    self.current, 1, EXECUTION, Optional.empty(),
                    JniSteeringExecutionContract.direct("rgn.seek", self.current)),
                new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS, input);
        }
        @Override
        public void close() {
            JniExecutionContract.finish(peer, peerDriver);
            population.close();
            engagement.close();
            peer.close();
            avoiding.close();
            plain.close();
            model.close();
            registry.close();
        }
    }
    private static NativeAvoidance.Permit permit(Observation self, NativeEngagement.Info info,
                                                 Revision population, Revision permit,
                                                 Optional<Revision> alternative) {
        var observed = info.observation();
        return new NativeAvoidance.Permit(
            permit, population, FRAME, self.body(), self.version(), self.time(), 1,
            List.of(new NativeAvoidance.Peer(observed.body(), observed.owner().orElseThrow(),
                                             observed.version(), info.receiptSequence(), 0,
                                             alternative)));
    }
    private static void refused(NativeSteeringExecution.Build built, Status status) {
        require(built.report().status() == status && !built.report().committed() &&
                    built.execution().isEmpty(),
                "refused " + status + " " + built.report());
    }
    private static void composition() {
        for (int kind = 0; kind < 3; kind++)
            try (var f = new Fixture()) {
                try (var execution = JniSteeringExecutionContract.owner(f.build(f.input(kind)))) {
                    require(kind == 0 || f.source.calls >= kind,
                            "native checks every eligible branch");
                    require(f.self.effects == 0, "preparation never actuates");
                    JniExecutionContract.begin(execution, f.self);
                    JniExecutionContract.finish(execution, f.self);
                }
            }
    }
    private static void contracts() {
        try (var f = new Fixture()) {
            var nominal = f.input(0);
            @SuppressWarnings({"unchecked", "rawtypes"})
            List<NativeAvoidance.Commitment> erased = (List)List.of("not a commitment");
            expect(ClassCastException.class,
                   () -> f.build(f.input(erased, nominal.permit(), LIMITS)));
            refused(f.build(f.input(nominal.commitments(), Optional.empty(), LIMITS)),
                    Status.MISSING_DATA);
            var p = nominal.permit().orElseThrow();
            var stale = new NativeAvoidance.Permit(p.revision(), p.population(), p.frame(),
                                                   p.body(), p.observationVersion() + 1,
                                                   p.sampledAt(), p.duration(), p.peers());
            refused(f.build(f.input(nominal.commitments(), Optional.of(stale), LIMITS)),
                    Status.STALE);
            var row = p.peers().getFirst();
            var staleReceipt =
                new NativeAvoidance.Peer(row.body(), row.execution(), row.observationVersion(),
                                         row.receiptSequence() + 1, 0, row.contingency());
            refused(f.build(f.input(nominal.commitments(),
                                    Optional.of(new NativeAvoidance.Permit(
                                        p.revision(), p.population(), p.frame(), p.body(),
                                        p.observationVersion(), p.sampledAt(), p.duration(),
                                        List.of(staleReceipt))),
                                    LIMITS)),
                    Status.STALE);
            refused(f.build(f.input(
                        List.of(nominal.commitments().getFirst(), nominal.commitments().getFirst()),
                        Optional.of(p), LIMITS)),
                    Status.INVALID);
            var shortBranch = f.commitment(Optional.of(f.branch(0, .5, BRANCH)), Optional.empty());
            refused(f.build(f.input(List.of(shortBranch),
                                    Optional.of(f.permit(Optional.of(BRANCH))), LIMITS)),
                    Status.UNSUPPORTED);
            var window = new Contingency.Window(
                WINDOW, List.of(f.branch(.5, 1, BRANCH), f.branch(0, 1, new Revision(903, 1))));
            refused(f.build(f.input(List.of(f.commitment(Optional.empty(), Optional.of(window))),
                                    Optional.of(f.permit(Optional.of(WINDOW))), LIMITS)),
                    Status.INVALID);
            var both = f.commitment(Optional.of(f.branch(0, 1, BRANCH)), Optional.of(window));
            refused(
                f.build(f.input(List.of(both), Optional.of(f.permit(Optional.of(WINDOW))), LIMITS)),
                Status.INVALID);
            f.source.overlap = true;
            refused(f.build(f.input(1)), Status.UNSUPPORTED);
            require(f.source.calls > 0 && f.self.effects == 0,
                    "unsafe alternate refused before effect");
        }
    }
    private static void ownership() throws Exception {
        try (var f = new Fixture()) {
            var failure = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        f.engagement.inspect();
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException, "sealed owner confinement");
            try (var execution = JniSteeringExecutionContract.owner(f.build(f.input(2)))) {
                expect(IllegalStateException.class, f.source.borrowed::remainingWork);
                require(!f.source.memory.scope().isAlive(), "scratch view expires");
                f.population.close();
                f.engagement.close();
                JniExecutionContract.begin(execution, f.self);
                JniExecutionContract.finish(execution, f.self);
            }
        }
        try (var f = new Fixture()) {
            var error = new IllegalArgumentException("original contingency cause");
            f.source.error = error;
            var failed = f.build(f.input(1));
            refused(failed, Status.CALLBACK_FAILURE);
            require(failed.report().failure().orElseThrow() == error, "first original cause");
            f.source.error = null;
            f.source.nested = () -> f.peer.resources();
            refused(f.build(f.input(1)), Status.CALLBACK_FAILURE);
        }
        try (var f = new Fixture()) {
            var input = f.input(0);
            f.engagement.close();
            expect(IllegalStateException.class, () -> f.build(input));
        }
    }
    private static void resources() {
        try (var f = new Fixture()) {
            for (var limits : List.of(new NativeAvoidance.Limits(0, 8, BYTES, BYTES),
                                      new NativeAvoidance.Limits(8, 0, BYTES, BYTES),
                                      new NativeAvoidance.Limits(8, 8, 0, BYTES),
                                      new NativeAvoidance.Limits(8, 8, BYTES, 0))) {
                var input = f.input(1);
                refused(f.build(f.input(input.commitments(), input.permit(), limits)),
                        Status.MEMORY_LIMIT);
            }
            refused(f.build(f.input(List.of(), Optional.empty(),
                                    new NativeAvoidance.Limits(0, 0, 0, 0))),
                    Status.MEMORY_LIMIT);
            f.source.overdraw = true;
            var exhausted = f.build(f.input(1));
            refused(exhausted, Status.WORK_LIMIT);
            require(exhausted.report().failure().isEmpty(),
                    "no synthetic cause on work refusal: " + exhausted.report());
            f.source.overdraw = false;
            f.source.ignoredAllocation = true;
            var result = f.build(f.input(1));
            refused(result, Status.MEMORY_LIMIT);
            require(result.report().failure().isEmpty(),
                    "ignored native scratch refusal stays a resource outcome");
            require(f.self.effects == 0, "resource refusals precede all self effects");
        }
    }
    private static void consumers() {
        try (var f = new Fixture();
             var execution = JniSteeringExecutionContract.owner(f.build(f.input(2)))) {
            var command = JniExecutionContract.command(execution.propose(f.self.current, .25));
            require(command.coordination().equals(Optional.of(PERMIT)),
                    "native command echoes host permit");
            var unknown = new NativeExecution.Receipt(
                command.execution(), command.sequence(), Disposition.UNKNOWN, Issue.NONE,
                MovementStatus.READY, MovementRefusal.NONE, Optional.empty(),
                command.regionalRevision(), command.regionalContinuation(), command.coordination(),
                command.steeringBoundary());
            execution.acknowledge(unknown);
            require(execution.pending().command().orElseThrow().equals(command),
                    "unknown retains pending effect");
            var applied = JniExecutionContract.apply(execution, f.self, command);
            var mismatch = new NativeExecution.Receipt(
                applied.execution(), applied.sequence(), applied.disposition(), applied.issue(),
                applied.detail(), applied.refusal(), applied.observation(),
                applied.regionalRevision(), applied.regionalContinuation(), Optional.empty(),
                applied.steeringBoundary());
            execution.acknowledge(mismatch);
            require(execution.pending().command().isPresent(),
                    "wrong coordination echo cannot settle");
            execution.acknowledge(applied);
            JniExecutionContract.finish(execution, f.self);
            require(f.self.current.state().position().x() > 0,
                    "physically integrated self arrival");
        }
        continuation();
    }
    private static void continuation() {
        try (var f = new Fixture()) {
            var initial = new NativeSteeringExecution.Attempt(
                f.self.current, 1, EXECUTION, Optional.of(new Revision(800, 1)),
                JniSteeringExecutionContract.direct("rgn.seek", f.self.current));
            try (var execution = JniSteeringExecutionContract.owner(NativeSteeringExecution.create(
                     f.avoiding, f.registry, f.model, new JniSteeringExecutionContract.World(),
                     initial, new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS,
                     f.input(0)))) {
                JniExecutionContract.begin(execution, f.self);
                for (int i = 0; execution.frontier().isEmpty() && i < 8; i++) {
                    var command =
                        JniExecutionContract.command(execution.propose(f.self.current, .25));
                    execution.acknowledge(JniExecutionContract.apply(execution, f.self, command));
                }
                var observed = execution.frontier().orElseThrow();
                while (f.peerDriver.current.time() < observed.time()) {
                    var command =
                        JniExecutionContract.command(f.peer.propose(f.peerDriver.current, .25));
                    f.peer.acknowledge(JniExecutionContract.apply(f.peer, f.peerDriver, command));
                }
                var pop = new Revision(POP.identity(), 2);
                try (var engagement = f.peer.engagement(BYTES).engagement().orElseThrow();
                     var population = population(observed, f.peerDriver.current, pop)) {
                    var before = execution.resources().work();
                    var input = new NativeAvoidance.Coordinated(
                        population, 0, true, Optional.empty(),
                        List.of(new NativeAvoidance.Commitment(1, engagement, 0, Optional.empty(),
                                                               Optional.empty())),
                        Optional.of(permit(observed, engagement.inspect(), pop,
                                           new Revision(PERMIT.identity(), 2), Optional.empty())),
                        LIMITS);
                    var next = execution.continueWith(
                        f.model,
                        new NativeSteeringExecution.Next(
                            observed, 1, Optional.empty(),
                            JniSteeringExecutionContract.direct("rgn.seek", observed)),
                        INPUTS, input);
                    require(next.report().status() == Status.READY && next.report().committed() &&
                                next.report().totalWork() > before,
                            "same grant coordinated continuation " + next.report());
                    var transition = JniExecutionContract.command(next.outcome());
                    require(transition.coordination().equals(
                                Optional.of(new Revision(PERMIT.identity(), 2))),
                            "new permit echoed by native transition");
                    engagement.close();
                    population.close();
                    execution.acknowledge(
                        JniExecutionContract.apply(execution, f.self, transition));
                    JniExecutionContract.finish(execution, f.self);
                }
            }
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
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI coordinated " + category + " passed");
    }
}
