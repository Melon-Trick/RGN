// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.AbstractList;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Iterator;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.modes.Flock.ActorRequest;
import rgn.motion.steering.modes.Flock.BatchLimits;
import rgn.motion.steering.modes.Flock.BatchOutcome;
import rgn.motion.steering.modes.Flock.Influence;
import rgn.motion.steering.modes.Flock.Limits;
import rgn.motion.steering.modes.Flock.Membership;
import rgn.motion.steering.modes.Flock.Request;
import rgn.motion.steering.modes.Flock.Settings;
import rgn.motion.steering.modes.Flock;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

final class FlockBatchContract {
    private static final Revision WORLD = new Revision(42, 1);
    private static final Revision FRAME = new Revision(43, 1);
    private static final Influence DISABLED = new Influence(0, 0);
    private static final Settings ALIGN = new Settings(DISABLED, DISABLED, new Influence(3, 1), 0, 0);
    private static final Settings COHERE = new Settings(DISABLED, new Influence(3, 1), DISABLED, 0, 2);

    private FlockBatchContract() {}

    static void run() {
        for (var size : List.of(new int[] {4, 3}, new int[] {16, 8}, new int[] {128, 16})) {
            var c25 = compare(size[0], size[1], false);
            var jni = compare(size[0], size[1], true);
            require(c25.evaluations().equals(jni.evaluations()) && c25.work() == jni.work() &&
                        c25.scratchPeakBytes() == jni.scratchPeakBytes(),
                    "JNI keeps the same preferences and native cost as C25");
        }
    }

    private record Fixture(AvoidanceSnapshot snapshot, Membership membership,
                           List<ActorRequest> requests, BatchLimits limits)
        implements AutoCloseable {
        @Override
        public void close() {
            snapshot.close();
        }
    }

    private static Fixture fixture(int actorCount, int requestCount, boolean jni) {
        var population = new Revision(44, actorCount);
        var actors = new ArrayList<Actor>(actorCount);
        var requests = new ArrayList<ActorRequest>(requestCount);
        for (int index = 0; index < actorCount; ++index) {
            var point = new Vec3(index, 0, 0);
            var state = new State(point, new Vec3(index % 2, 0, 0),
                index % 2 == 0 ? OptionalLong.of(1) : OptionalLong.empty(), 0);
            var owner = index % 2 == 0 ? Optional.of(new Revision(45, index + 1)) : Optional.<Revision>empty();
            var observed = new Observation(index + 1, WORLD, 1, 0, state, owner);
            actors.add(new Actor(observed, new Bounds(new Vec3(index - .125, -.125, -.125),
                new Vec3(index + .125, .125, .125)), true));
            if (index < requestCount - 1 || index == actorCount - 1) {
                requests.add(new ActorRequest(index, observed, FRAME, index % 2 == 0 ? ALIGN : COHERE));
            }
        }
        var groups = new long[actorCount];
        Arrays.fill(groups, Long.MIN_VALUE + 1);
        var membership = new Membership(population, groups);
        var shared = new Limits(8192, 8L * actorCount, 64, 8, 4096);
        var limits = new BatchLimits(shared, requestCount);
        var region = new Bounds(new Vec3(-16, -16, -16), new Vec3(actorCount + 16, 16, 16));
        var snapshotInput = new AvoidanceSnapshot.Metadata(WORLD, population, FRAME, region, 0, 0);
        var separation = new AvoidanceSnapshot.Separation(1, 2, .5, 0);
        var projection = new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0);
        var snapshotLimits = new AvoidanceSnapshot.Limits(65536, 1 << 18, actorCount, 4, 1 << 18);
        var built = jni ? NativePopulation.build(snapshotInput, actors, separation, projection,
                                                 snapshotLimits)
                        : AvoidanceSnapshot.build(snapshotInput, actors, separation, projection,
                                                  snapshotLimits);
        var snapshot = built.snapshot().orElseThrow(() -> new AssertionError(built));
        return new Fixture(snapshot, membership, requests, limits);
    }

    private static BatchOutcome compare(int actorCount, int requestCount, boolean jni) {
        var f = fixture(actorCount, requestCount, jni);
        var snapshot = f.snapshot();
        var membership = f.membership();
        var requests = f.requests();
        var limits = f.limits();
        var shared = limits.shared();
        BatchOutcome batch;
        try (f) {
            batch = Flock.evaluateBatch(snapshot, membership, requests, limits);
            require(batch.status() == Status.READY && batch.unprocessed() == 0
                && batch.evaluations().size() == requestCount, "complete batch " + batch);
            long individualWork = 0, individualWire = 0, peakScratch = 0;
            for (int index = 0; index < requestCount; ++index) {
                var request = requests.get(index);
                var single = Flock.evaluate(snapshot,
                    new Request(request.actorIndex(), request.observed(), request.frame(), membership, request.settings()),
                    shared);
                var entry = batch.evaluations().get(index);
                require(single.status() == Status.READY && entry.status() == single.status()
                    && entry.preferences().equals(single.preferences()) && entry.candidates() == single.candidates()
                    && entry.work() + actorCount == single.work() && entry.scratchPeakBytes() == single.scratchPeakBytes(),
                    "same preferences and native cost, including mixed owner and support flags");
                individualWork += single.work();
                individualWire += single.wireBytes();
                peakScratch = Math.max(peakScratch, single.scratchPeakBytes());
            }
            require(batch.work() == individualWork - (long) actorCount * (requestCount - 1)
                && batch.wireBytes() * requestCount == individualWire && batch.scratchPeakBytes() == peakScratch,
                "one shared encoding and one set of wire buffers per batch");
            if (actorCount == 4) {
                refusals(snapshot, membership, requests, limits, batch);
            }
            System.out.printf("Flock %s A=%d G=%d: work=%d/%d wireBytes=%d/%d scratchPeak=%d%n",
                              jni ? "JNI" : "C25", actorCount, requestCount, batch.work(),
                              individualWork, batch.wireBytes(), individualWire, peakScratch);
        }
        require(batch.evaluations().getFirst().preferences().orElseThrow().velocity().isPresent(),
            "returned preferences own their values after snapshot closure");
        try {
            Flock.evaluateBatch(snapshot, membership, List.of(), limits);
            throw new AssertionError("closed snapshot was accepted");
        } catch (IllegalStateException expected) {
            require(expected.getMessage().contains("closed"), "snapshot lifetime");
        }
        return batch;
    }

    private static void refusals(AvoidanceSnapshot snapshot, Membership membership, List<ActorRequest> requests,
                                 BatchLimits limits, BatchOutcome reference) {
        var shared = limits.shared();
        int count = requests.size(), actorCount = membership.groups().length;
        var first = requests.getFirst();
        var wrongBody = new ActorRequest(1, first.observed(), FRAME, first.settings());
        var wrongFrame = new ActorRequest(0, first.observed(), new Revision(43, 2), first.settings());
        var invalidIndex = new ActorRequest(-1, first.observed(), FRAME, first.settings());
        var mixed = Flock.evaluateBatch(snapshot, membership, List.of(wrongBody, wrongFrame, first), limits);
        require(mixed.status() == Status.READY && mixed.unprocessed() == 0
            && mixed.evaluations().get(0).status() == Status.STALE
            && mixed.evaluations().get(1).status() == Status.INVALID
            && mixed.evaluations().getLast().equals(reference.evaluations().getFirst()),
            "refused observations do not contaminate a subsequent result");
        var invalid = Flock.evaluateBatch(snapshot, membership, List.of(first, invalidIndex), limits);
        require(invalid.evaluations().getLast().status() == Status.INVALID
            && invalid.evaluations().getLast().work() == 0, "invalid index is an attempted local refusal");
        var stale = Flock.evaluateBatch(snapshot,
            new Membership(new Revision(44, membership.population().revision() + 1), membership.groups()), requests, limits);
        require(stale.status() == Status.READY && stale.evaluations().stream().allMatch(entry -> entry.status() == Status.STALE
            && entry.preferences().isEmpty()), "population revision binds every result");

        var firstWork = actorCount + reference.evaluations().getFirst().work();
        var exact = new BatchLimits(new Limits(firstWork, shared.maximumGroupBytes(), 64, 8, 4096), count);
        var limited = Flock.evaluateBatch(snapshot, membership, requests, exact);
        require(limited.status() == Status.WORK_LIMIT && limited.unprocessed() == count - 1
            && limited.evaluations().equals(reference.evaluations().subList(0, 1))
            && limited.work() == firstWork, "exact credit boundary stops before next request");
        require(Flock.evaluateBatch(snapshot, membership, List.of(first), exact).status() == Status.READY,
            "an exhausted budget can complete its last request");
        var shortWork = new BatchLimits(new Limits(firstWork - 1, shared.maximumGroupBytes(), 64, 8, 4096), count);
        var interrupted = Flock.evaluateBatch(snapshot, membership, requests, shortWork);
        require(interrupted.status() == Status.WORK_LIMIT && interrupted.unprocessed() == count - 1
            && interrupted.evaluations().size() == 1 && interrupted.evaluations().getFirst().status() == Status.WORK_LIMIT,
            "native refusal appears as an attempted entry");

        var cap = Flock.evaluateBatch(snapshot, membership, requests, new BatchLimits(shared, count - 1));
        var wire = new Limits(8192, shared.maximumGroupBytes(), 64, 8, reference.wireBytes() - 1);
        var noWire = Flock.evaluateBatch(snapshot, membership, requests, new BatchLimits(wire, count));
        var group = new Limits(8192, shared.maximumGroupBytes() - 1, 64, 8, 4096);
        var noGroups = Flock.evaluateBatch(snapshot, membership, requests, new BatchLimits(group, count));
        var empty = Flock.evaluateBatch(snapshot, membership, List.of(), limits);
        var exactScratch =
            new Limits(shared.work(), shared.maximumGroupBytes(), reference.scratchPeakBytes(),
                       shared.maximumCandidates(), reference.wireBytes());
        var shortScratch =
            new Limits(shared.work(), shared.maximumGroupBytes(), reference.scratchPeakBytes() - 1,
                       shared.maximumCandidates(), reference.wireBytes());
        var enough = Flock.evaluateBatch(snapshot, membership, requests,
                                         new BatchLimits(exactScratch, count));
        var noScratch = Flock.evaluateBatch(snapshot, membership, requests,
                                            new BatchLimits(shortScratch, count));
        require(cap.status() == Status.MEMORY_LIMIT && cap.evaluations().isEmpty() && cap.unprocessed() == count
            && cap.wireBytes() == 0 && noWire.status() == Status.MEMORY_LIMIT && noWire.unprocessed() == count
            && noWire.work() == 0 && noGroups.status() == Status.MEMORY_LIMIT && noGroups.wireBytes() == 0
            && empty.status() == Status.READY && empty.evaluations().isEmpty() && empty.wireBytes() == 0,
            "batch count, wire, and group byte caps apply independently");
        require(enough.equals(reference) && noScratch.status() == Status.READY &&
                    noScratch.work() == actorCount &&
                    noScratch.evaluations().stream().allMatch(
                        entry
                        -> entry.status() == Status.MEMORY_LIMIT && entry.work() == 0 &&
                               entry.scratchPeakBytes() == 0),
                "scratch cap applies to each attempt and exact wire has the same result");
    }

    static void sequential() {
        try (var f = fixture(4, 3, true)) {
            var baseline =
                Flock.evaluateBatch(f.snapshot(), f.membership(), f.requests(), f.limits());
            var reads = new AtomicInteger();
            var iterators = new AtomicInteger();
            var sequence = new AbstractList<ActorRequest>() {
                @Override
                public ActorRequest get(int index) {
                    throw new AssertionError("The batch needs an iterator");
                }
                @Override
                public int size() {
                    return f.requests().size();
                }
                @Override
                public Iterator<ActorRequest> iterator() {
                    iterators.incrementAndGet();
                    return new Iterator<>() {
                        private final Iterator<ActorRequest> source = f.requests().iterator();
                        @Override
                        public boolean hasNext() {
                            return source.hasNext();
                        }
                        @Override
                        public ActorRequest next() {
                            reads.incrementAndGet();
                            return source.next();
                        }
                    };
                }
            };
            var refused =
                Flock.evaluateBatch(f.snapshot(), f.membership(), sequence,
                                    new BatchLimits(f.limits().shared(), sequence.size() - 1));
            require(refused.status() == Status.MEMORY_LIMIT && iterators.get() == 0,
                    "request cap is checked before creating the iterator");
            var shared = f.limits().shared();
            long firstCost =
                f.membership().groups().length + baseline.evaluations().getFirst().work();
            var exact =
                new Limits(firstCost, shared.maximumGroupBytes(), shared.maximumScratchBytes(),
                           shared.maximumCandidates(), baseline.wireBytes());
            var prefix = Flock.evaluateBatch(f.snapshot(), f.membership(), sequence,
                                             new BatchLimits(exact, sequence.size()));
            require(prefix.status() == Status.WORK_LIMIT && iterators.get() == 1 &&
                        reads.get() == 1 &&
                        prefix.evaluations().equals(baseline.evaluations().subList(0, 1)),
                    "one sequential pass and no attempt to read the exhausted suffix");
            try {
                prefix.evaluations().clear();
                throw new AssertionError("Published evaluations must be immutable");
            } catch (UnsupportedOperationException expected) {
                require(prefix.evaluations().size() == 1, "unchanged completed prefix");
            }
        }
    }

    static void ownership() throws InterruptedException {
        try (var f = fixture(4, 3, true)) {
            var failure = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        Flock.evaluateBatch(f.snapshot(), f.membership(), f.requests(), f.limits());
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException,
                    "confined to the creating thread");

            var original = new IllegalStateException("List changed during iteration");
            var interrupted = new AbstractList<ActorRequest>() {
                @Override
                public int size() {
                    return f.requests().size();
                }
                @Override
                public ActorRequest get(int index) {
                    if (index == 1)
                        throw original;
                    return f.requests().get(index);
                }
            };
            try {
                Flock.evaluateBatch(f.snapshot(), f.membership(), interrupted, f.limits());
                throw new AssertionError("Callback failure must abort publication");
            } catch (IllegalStateException error) {
                require(error == original, "the exact list exception survives native cleanup");
            }
            var closing = new AbstractList<ActorRequest>() {
                @Override
                public int size() {
                    return f.requests().size();
                }
                @Override
                public ActorRequest get(int index) {
                    f.snapshot().close();
                    throw new AssertionError("Reentrant close retired a borrowed snapshot");
                }
            };
            try {
                Flock.evaluateBatch(f.snapshot(), f.membership(), closing, f.limits());
                throw new AssertionError("Reentrant close must abort publication");
            } catch (IllegalStateException error) {
                require(error.getMessage().contains("Reentrant"), "reentrant close is rejected");
            }
            require(Flock.evaluateBatch(f.snapshot(), f.membership(), f.requests(), f.limits())
                            .status() == Status.READY,
                    "failed batch releases its borrow");
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
