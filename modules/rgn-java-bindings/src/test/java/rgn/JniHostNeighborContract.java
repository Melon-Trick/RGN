// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.NeighborIndex;
import rgn.motion.avoidance.NeighborIndex.Outcome;
import rgn.motion.avoidance.NeighborIndex.Reply;
import rgn.motion.avoidance.NeighborSnapshot;
import rgn.motion.avoidance.NeighborSnapshot.Actor;
import rgn.motion.avoidance.NeighborSnapshot.Description;
import rgn.motion.avoidance.NeighborSnapshot.Detail;
import rgn.motion.avoidance.NeighborSnapshot.IndexLimits;
import rgn.motion.avoidance.NeighborSnapshot.Knowledge;
import rgn.motion.avoidance.NeighborSnapshot.Query;
import rgn.motion.avoidance.NeighborSnapshot.QueryLimits;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

public final class JniHostNeighborContract {
    private static final long WORK = 1_000_000, BYTES = 1 << 20;
    private static final Revision POPULATION = new Revision(80, 3), FRAME = new Revision(99, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Description DESCRIPTION =
        new Description(POPULATION, FRAME, 0, 2, Optional.of(bounds(0, 100)));
    private static final IndexLimits LIMITS = new IndexLimits(WORK, BYTES, 32, 32, BYTES);
    private static final QueryLimits READ = new QueryLimits(WORK, BYTES);
    private static final AvoidanceSnapshot.Separation SEPARATION =
        new AvoidanceSnapshot.Separation(1, 1, 1, 0);
    private static final AvoidanceSnapshot.Projection PROJECTION =
        new AvoidanceSnapshot.Projection(new Vec3(0, 0, 1), 1e-8, 1e-8, 1e-8);

    private static void require(boolean condition, String reason) {
        if (!condition)
            throw new AssertionError(reason);
    }

    private static Bounds bounds(double x, double radius) {
        return new Bounds(new Vec3(x - radius, -radius, -radius),
                          new Vec3(x + radius, radius, radius));
    }

    private static List<Actor> actors(Observation self, double peerX) {
        var peer = new Observation(-7, self.source(), 1, 0,
                                   new State(new Vec3(peerX, 0, 0), ZERO, OptionalLong.empty(), 0),
                                   Optional.empty());
        return List.of(
            new Actor(self, bounds(0, .3), Knowledge.LINEAR_VELOCITY, Optional.empty()),
            new Actor(peer, bounds(peerX, .3), Knowledge.POSITION_ONLY, Optional.empty()));
    }

    private static Query query(Bounds envelope) {
        return new Query(POPULATION, FRAME, 1, envelope, OptionalLong.empty());
    }

    private static NeighborSnapshot open(NeighborSnapshot.Build result) {
        require(result.report().status() == Status.READY, result.report().toString());
        return result.snapshot().orElseThrow();
    }

    private static boolean overlaps(Bounds a, Bounds b) {
        return a.minimum().x() <= b.maximum().x() && b.minimum().x() <= a.maximum().x() &&
            a.minimum().y() <= b.maximum().y() && b.minimum().y() <= a.maximum().y() &&
            a.minimum().z() <= b.maximum().z() && b.minimum().z() <= a.maximum().z();
    }

    private static final class Index implements NeighborIndex {
        final List<Actor> actors;
        int calls;

        Index(List<Actor> actors) { this.actors = List.copyOf(actors); }

        @Override
        public Reply query(Query query, int capacity, long availableWork) {
            ++calls;
            if (availableWork < actors.size())
                return new Reply(POPULATION, Outcome.WORK_LIMIT, 0, new int[0], 0);
            var matches = new int[actors.size()];
            int size = 0;
            for (int index = 0; index < actors.size(); ++index) {
                var actor = actors.get(index);
                if (query.excluded().orElse(0) != actor.observation().body() &&
                    overlaps(query.envelope(), actor.envelope()))
                    matches[size++] = index;
            }
            return size > capacity
                ? new Reply(POPULATION, Outcome.OUTPUT_LIMIT, size, new int[0], actors.size())
                : new Reply(POPULATION, Outcome.READY, size, Arrays.copyOf(matches, size),
                            actors.size());
        }
    }

    private static void composition() {
        var self = JniSteeringExecutionContract.driver(false).current;
        var input = new ArrayList<>(actors(self, 3));
        var index = new Index(input);
        var built = NeighborSnapshot.indexed(DESCRIPTION, input, index, LIMITS);
        try (var snapshot = open(built)) {
            input.clear();
            var facts = snapshot.inspect();
            require(facts.world().orElseThrow().equals(self.source()) &&
                        facts.statistics().actors() == 2 && facts.statistics().nodes() == 0 &&
                        facts.statistics().indexBytes() == 0 && index.calls == 0,
                    "The host index is retained without building a native BVH");
            var output = new long[] {-1, -1, 71};
            var read = snapshot.query(query(bounds(0, 4)), output, READ);
            require(read.published() && Arrays.equals(output, new long[] {0, 1, 71}),
                    "Host results use the captured order and preserve the suffix");
            var withoutSelf =
                new Query(POPULATION, FRAME, 2, bounds(0, 4), OptionalLong.of(self.body()));
            read = snapshot.query(withoutSelf, output, READ);
            require(read.published() && read.indexResult().orElseThrow().count() == 1 &&
                        output[0] == 1 &&
                        snapshot.actor(1).orElseThrow().observation().body() == -7,
                    "Exclusion and captured observations");
        }
    }

    private static void contracts() {
        var self = JniSteeringExecutionContract.driver(false).current;
        var actors = actors(self, 3);
        var index = new Index(actors);
        try (var source = open(NeighborSnapshot.indexed(DESCRIPTION, actors, index, LIMITS))) {
            var stale =
                new Query(new Revision(80, 4), FRAME, 1, bounds(0, 4), OptionalLong.empty());
            refuses(source, stale, Detail.STALE);
            var wrongFrame =
                new Query(POPULATION, new Revision(99, 2), 1, bounds(0, 4), OptionalLong.empty());
            refuses(source, wrongFrame, Detail.INCOMPATIBLE_FRAME);
            refuses(source, query(bounds(105, 1)), Detail.MISSING_COVERAGE);
            require(index.calls == 0, "Native admission precedes host calls");
            var shortOutput = new long[] {83};
            var result = source.query(query(bounds(0, 4)), shortOutput, READ);
            require(!result.published() &&
                        result.indexResult().orElseThrow().requiredCount() == 2 &&
                        result.indexResult().orElseThrow().detail() == Detail.OUTPUT_LIMIT &&
                        shortOutput[0] == 83,
                    "Insufficient output preserves the exact total");
        }
        for (var malformed : List.of(new int[] {0, 0}, new int[] {1, 0}, new int[] {0, 2},
                                     new int[] {-1}, new int[] {1})) {
            NeighborIndex broken =
                (query, capacity,
                 work) -> new Reply(POPULATION, Outcome.READY, malformed.length, malformed, 0);
            try (var source = open(NeighborSnapshot.indexed(DESCRIPTION, actors, broken, LIMITS))) {
                refuses(source, query(bounds(0, 1)), Detail.INVALID_INPUT);
            }
        }
        NeighborIndex old =
            (query, capacity,
             work) -> new Reply(new Revision(80, 2), Outcome.READY, 0, new int[0], 0);
        try (var source = open(NeighborSnapshot.indexed(DESCRIPTION, actors, old, LIMITS))) {
            refuses(source, query(bounds(0, 1)), Detail.STALE);
        }
        NeighborIndex includesSelf =
            (query, capacity, work) -> new Reply(POPULATION, Outcome.READY, 1, new int[] {0}, 0);
        try (var source =
                 open(NeighborSnapshot.indexed(DESCRIPTION, actors, includesSelf, LIMITS))) {
            var excluded =
                new Query(POPULATION, FRAME, 1, bounds(0, 1), OptionalLong.of(self.body()));
            refuses(source, excluded, Detail.INVALID_INPUT);
        }
        var duplicate = NeighborSnapshot.indexed(
            DESCRIPTION, List.of(actors.getFirst(), actors.getFirst()), index, LIMITS);
        require(duplicate.report().detail() == Detail.DUPLICATE_BODY &&
                    duplicate.snapshot().isEmpty(),
                "Invalid initial actor table never publishes");
    }

    private static void refuses(NeighborSnapshot source, Query query, Detail detail) {
        var output = new long[] {83, 84};
        var result = source.query(query, output, READ);
        require(!result.published() && result.indexResult().orElseThrow().detail() == detail &&
                    Arrays.equals(output, new long[] {83, 84}),
                "Atomic refusal " + result);
    }

    private static void resources() {
        var actors = actors(JniSteeringExecutionContract.driver(false).current, 3);
        var index = new Index(actors);
        var built = NeighborSnapshot.indexed(DESCRIPTION, actors, index, LIMITS);
        var setup = built.report();
        try (var baseline = open(built)) {
            var complete = baseline.query(query(bounds(0, 4)), new long[2], READ);
            var output = new long[] {71, 72};
            var shortRead = baseline.query(query(bounds(0, 4)), output,
                                           new QueryLimits(complete.work() - 1, BYTES));
            require(shortRead.status() == Status.WORK_LIMIT && !shortRead.published() &&
                        output[0] == 71 && output[1] == 72 &&
                        baseline.inspect().setupWork() == setup.work(),
                    "Post-callback work refusal leaves the caller array and setup credits intact");
            var exact = baseline.query(query(bounds(0, 4)), output,
                                       new QueryLimits(complete.work(), complete.peakBytes()));
            require(exact.published() && output[0] == 0 && output[1] == 1,
                    "Exact read work and scratch succeed");
        }
        var exact = new IndexLimits(setup.work(), setup.peakBytes(), 2, 2, setup.handleBytes());
        try (var snapshot = open(NeighborSnapshot.indexed(DESCRIPTION, actors, index, exact))) {
            require(snapshot.inspect().setupWork() == exact.work(), "Exact setup budget succeeds");
        }
        var lessMemory = new IndexLimits(WORK, setup.peakBytes() - 1, 2, 2, BYTES);
        require(
            NeighborSnapshot.indexed(DESCRIPTION, actors, index, lessMemory).report().status() ==
                Status.MEMORY_LIMIT,
            "Scratch and actor snapshot share the build cap");
        var limited = new IndexLimits(WORK, BYTES, 2, 1, BYTES);
        try (var snapshot = open(NeighborSnapshot.indexed(DESCRIPTION, actors, index, limited))) {
            refuses(snapshot, query(bounds(0, 4)), Detail.OUTPUT_LIMIT);
        }
        NeighborIndex overdraw =
            (query, capacity,
             available) -> new Reply(POPULATION, Outcome.READY, 0, new int[0], available + 1);
        try (var snapshot = open(NeighborSnapshot.indexed(DESCRIPTION, actors, overdraw, LIMITS))) {
            refuses(snapshot, query(bounds(0, 4)), Detail.WORK_LIMIT);
        }
    }

    private static void ownership() throws Exception {
        var actors = actors(JniSteeringExecutionContract.driver(false).current, 3);
        var failure = new IllegalArgumentException("Host index failure");
        NeighborIndex throwing = (query, capacity, work) -> { throw failure; };
        try (var source = open(NeighborSnapshot.indexed(DESCRIPTION, actors, throwing, LIMITS))) {
            var output = new long[] {71, 72};
            try {
                source.query(query(bounds(0, 4)), output, READ);
                throw new AssertionError("Expected original cause");
            } catch (IllegalArgumentException actual) {
                require(actual == failure && output[0] == 71 && output[1] == 72,
                        "Callback failure leaves output untouched");
            }
        }
        var borrowed = new AtomicReference<NeighborSnapshot>();
        NeighborIndex reentrant = (query, capacity, work) -> {
            borrowed.get().query(query, new long[2], READ);
            throw new AssertionError("Expected native owner guard");
        };
        try (var source = open(NeighborSnapshot.indexed(DESCRIPTION, actors, reentrant, LIMITS));
             var alias = open(source.share(BYTES))) {
            borrowed.set(alias);
            var output = new long[] {73, 74};
            try {
                source.query(query(bounds(0, 4)), output, READ);
                throw new AssertionError("Expected reentry refusal");
            } catch (IllegalStateException error) {
                require(Arrays.equals(output, new long[] {73, 74}),
                        "An alias cannot reenter the shared callback scratch");
            }
        }
        var index = new Index(actors);
        try (var source = open(NeighborSnapshot.indexed(DESCRIPTION, actors, index, LIMITS));
             var alias = open(source.share(BYTES))) {
            source.close();
            var refused = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        alias.query(query(bounds(0, 4)), new long[2], READ);
                    } catch (Throwable error) {
                        refused.set(error);
                    }
                })
                .join();
            require(refused.get() instanceof WrongThreadException && index.calls == 0,
                    "Owner confinement precedes callback");
            require(alias.query(query(bounds(0, 4)), new long[2], READ).published() &&
                        index.calls == 1,
                    "The retained alias has the real callback after origin close");
        }
    }

    private static void consumers() {
        for (boolean blocked : List.of(false, true)) {
            var driver = JniSteeringExecutionContract.driver(false);
            var actors = actors(driver.current, blocked ? .4 : 20);
            var index = new Index(actors);
            try (var source = open(NeighborSnapshot.indexed(DESCRIPTION, actors, index, LIMITS));
                 var snapshot =
                     source.prepare(driver.current.source(), SEPARATION, PROJECTION, BYTES)
                         .snapshot()
                         .orElseThrow();
                 var registry = JniSteeringExecutionContract.registry();
                 var profile = JniSteeringExecutionContract.profile(Optional.empty(), true);
                 var model = JniSteeringExecutionContract.model()) {
                source.close();
                var built = NativeSteeringExecution.create(
                    profile, registry, model, new JniSteeringExecutionContract.World(),
                    new NativeSteeringExecution.Attempt(
                        driver.current, 1, new Revision(500, 1), Optional.empty(),
                        JniSteeringExecutionContract.direct("rgn.seek", driver.current)),
                    new NativeSteeringExecution.Limits(WORK, BYTES, BYTES),
                    new NativeInputs.Limits(16, 4096, BYTES, BYTES),
                    new NativeAvoidance.Independent(NativePopulation.nativeValue(snapshot), 0, true,
                                                    Optional.empty()));
                require(index.calls > 0 && driver.effects == 0,
                        "The real avoidance solver queried the retained host");
                if (blocked) {
                    require(built.execution().isEmpty() &&
                                built.report().status() == Status.UNSUPPORTED,
                            "An overlapping actor prevents admission");
                } else {
                    try (var execution = JniSteeringExecutionContract.owner(built)) {
                        JniExecutionContract.begin(execution, driver);
                        JniExecutionContract.finish(execution, driver);
                        require(driver.effects > 1,
                                "Apply the admitted phase through observed receipts");
                    }
                }
            }
        }
    }

    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS host neighbor index " + category);
    }
}
