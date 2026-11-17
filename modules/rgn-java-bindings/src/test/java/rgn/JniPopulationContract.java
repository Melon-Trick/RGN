// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.motion.avoidance.NeighborSnapshot;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.movement.Observation;
import rgn.movement.MovementRefusal;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

/** Native index, resources and actual physical avoidance consumers; no Java spatial algorithm. */
public final class JniPopulationContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), FRAME = new Revision(99, 1),
                                  POP = new Revision(Long.MIN_VALUE + 1, 3),
                                  EXECUTION = new Revision(500, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final NeighborSnapshot.Limits LIMITS =
        new NeighborSnapshot.Limits(WORK, BYTES, BYTES, 512, 8, BYTES, BYTES);
    private static final NeighborSnapshot.QueryLimits QUERY =
        new NeighborSnapshot.QueryLimits(WORK, BYTES);
    private static final AvoidanceSnapshot.Separation SEPARATION =
        new AvoidanceSnapshot.Separation(1, 1, 1, 0);
    private static final AvoidanceSnapshot.Projection PROJECTION =
        new AvoidanceSnapshot.Projection(new Vec3(0, 0, 1), 1e-8, 1e-8, 1e-8);
    private static final AvoidanceSnapshot.Limits SNAPSHOT_LIMITS =
        new AvoidanceSnapshot.Limits(WORK, BYTES, 512, 8, BYTES);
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
    private static Bounds bounds(double x, double y, double z, double radius) {
        return new Bounds(new Vec3(x - radius, y - radius, z - radius),
                          new Vec3(x + radius, y + radius, z + radius));
    }
    private static NeighborSnapshot.Description description(Optional<Bounds> coverage) {
        return new NeighborSnapshot.Description(POP, FRAME, 0, 2, coverage);
    }
    private static NeighborSnapshot.Description description() {
        return description(Optional.of(bounds(0, 0, 0, 100)));
    }
    private static NeighborSnapshot.Actor actor(long body, double x, boolean known) {
        return new NeighborSnapshot.Actor(
            new Observation(body, WORLD, 1, 0,
                            new State(new Vec3(x, 0, 0), ZERO, OptionalLong.empty(), 42),
                            Optional.empty()),
            bounds(x, 0, 0, .3),
            known ? NeighborSnapshot.Knowledge.LINEAR_VELOCITY
                  : NeighborSnapshot.Knowledge.POSITION_ONLY,
            Optional.empty());
    }
    private static NeighborSnapshot neighbors(NeighborSnapshot.Build build) {
        require(build.report().status() == Status.READY && build.report().failure().isEmpty(),
                "index " + build.report());
        return build.snapshot().orElseThrow();
    }
    private static NativePopulation prepared(AvoidanceSnapshot.Preparation build) {
        require(build.report().status() == Status.READY, "prepared " + build.report());
        return NativePopulation.nativeValue(build.snapshot().orElseThrow());
    }
    private static AvoidanceSnapshot.Build snapshot(Revision world,
        List<AvoidanceSnapshot.Actor> actors, AvoidanceSnapshot.Limits limits) {
        return AvoidanceSnapshot.build(
            new AvoidanceSnapshot.Metadata(world, POP, FRAME,
                                           description().coverage().orElseThrow(), 0, 2),
            actors, SEPARATION, PROJECTION, limits);
    }
    private static AvoidanceSnapshot.Actor snapshotActor(long body, double x, boolean known) {
        var source = actor(body, x, known);
        return new AvoidanceSnapshot.Actor(source.observation(), source.envelope(), known);
    }
    private static NativePopulation snapshotOwner(AvoidanceSnapshot.Build built) {
        require(built.status() == Status.READY, "snapshot " + built);
        return NativePopulation.nativeValue(built.snapshot().orElseThrow());
    }
    private static void snapshotContracts() {
        AvoidanceSnapshot foreign = () -> {};
        expect(IllegalArgumentException.class, foreign::inspect);
        expect(IllegalArgumentException.class, () -> foreign.share(BYTES));
        var actors = List.of(snapshotActor(BODY, 0, true), snapshotActor(-1, 3, false));
        var stale = snapshot(new Revision(WORLD.identity(), WORLD.revision() + 1),
                             actors, SNAPSHOT_LIMITS);
        require(stale.status() == Status.STALE && stale.snapshot().isEmpty() &&
                    stale.residentBytes() == 0,
                "public metadata rejects an actor from another world");
        var empty = snapshot(WORLD, List.of(), SNAPSHOT_LIMITS);
        require(empty.status() == Status.INVALID && empty.snapshot().isEmpty(),
                "public factory requires a nonempty population");
        var built = snapshot(WORLD, actors, SNAPSHOT_LIMITS);
        require(built.status() == Status.READY, "public population published");
        try (var population = built.snapshot().orElseThrow()) {
            var info = population.inspect();
            require(info.neighbors().description().equals(description()) &&
                        info.neighbors().world().orElseThrow().equals(WORLD) &&
                        info.neighbors().statistics().actors() == actors.size() &&
                        info.separation().equals(SEPARATION) &&
                        info.projection().equals(PROJECTION),
                    "public metadata, observations and settings reach the native owner");
            var refused = population.share(0);
            require(refused.report().status() == Status.MEMORY_LIMIT &&
                        refused.snapshot().isEmpty() && refused.report().work() == 0,
                    "public share checks its handle before publishing an alias");
            var shared = population.share(refused.report().handleBytes());
            require(shared.report().status() == Status.READY && shared.report().work() == 0 &&
                        shared.report().totalSetupWork() == info.neighbors().setupWork(),
                    "a shared population preserves its original setup grant");
            try (var alias = shared.snapshot().orElseThrow()) {
                population.close();
                require(alias.inspect().equals(info), "public alias retains settings and index");
            }
        }
    }
    private static void snapshotResources() {
        var actors = List.of(snapshotActor(BODY, 0, true), snapshotActor(-1, 3, false));
        var baseline = snapshot(WORLD, actors, SNAPSHOT_LIMITS);
        try (var population = snapshotOwner(baseline)) {
            var inspected = population.inspect();
            require(baseline.residentBytes() > 0 &&
                        baseline.peakBytes() >= baseline.residentBytes() &&
                        inspected.neighbors().setupWork() == baseline.work() &&
                        population.inspect().equals(inspected) &&
                        population.share(0).report().totalSetupWork() == baseline.work(),
                    "report includes the native setup and control bytes");
        }
        for (boolean work : List.of(false, true)) {
            var exact = new AvoidanceSnapshot.Limits(baseline.work(), baseline.peakBytes(),
                                                     512, 8, BYTES);
            try (var population = snapshotOwner(snapshot(WORLD, actors, exact))) {
                require(population.inspect().neighbors().statistics().actors() == actors.size(),
                        "accepts exact native resource requirements");
            }
            var shortLimit = new AvoidanceSnapshot.Limits(baseline.work() - (work ? 1 : 0),
                baseline.peakBytes() - (work ? 0 : 1), 512, 8, BYTES);
            var refused = snapshot(WORLD, actors, shortLimit);
            require(refused.status() == (work ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                        refused.snapshot().isEmpty() && refused.residentBytes() == 0,
                    "one unit short never publishes");
        }
        var unread = new AbstractList<AvoidanceSnapshot.Actor>() {
            @Override public int size() { return 2; }
            @Override public AvoidanceSnapshot.Actor get(int index) {
                throw new AssertionError("Preflight must not read an actor");
            }
        };
        var shortWire = new AvoidanceSnapshot.Limits(WORK, BYTES, 512, 8, 1);
        require(snapshot(WORLD, unread, shortWire).status() == Status.MEMORY_LIMIT,
                "input budget checked before list access");
    }
    private static void snapshotOwnership() {
        var actor = snapshotActor(BODY, 0, true);
        var failure = new IllegalArgumentException("Second observation unavailable");
        var interrupted = new AbstractList<AvoidanceSnapshot.Actor>() {
            @Override public int size() { return 2; }
            @Override public AvoidanceSnapshot.Actor get(int index) {
                if (index == 0)
                    return actor;
                throw failure;
            }
        };
        try {
            snapshot(WORLD, interrupted, SNAPSHOT_LIMITS);
            throw new AssertionError("Incomplete observations must not publish");
        } catch (IllegalArgumentException error) {
            require(error == failure, "the original list failure reaches the caller");
        }
        var input = new ArrayList<>(List.of(actor));
        try (var population = snapshotOwner(snapshot(WORLD, input, SNAPSHOT_LIMITS));
             var alias = prepared(population.share(BYTES))) {
            var refused = population.neighbors(0);
            require(refused.report().status() == Status.MEMORY_LIMIT &&
                        refused.snapshot().isEmpty(),
                    "The observation alias has an explicit handle quota");
            try (var observed = neighbors(population.neighbors(refused.report().handleBytes()))) {
                input.clear();
                population.close();
                var output = new long[] {-1};
                require(
                    observed.inspect().setupWork() == alias.share(0).report().totalSetupWork() &&
                        observed.query(query(bounds(0, 0, 0, 1)), output, QUERY).published() &&
                        output[0] == 0 &&
                        observed.actor(0).orElseThrow().observation().equals(actor.observation()),
                    "The prepared factory shares the same index and grant with its reader");
            }
            require(alias.inspect().neighbors().statistics().actors() == 1,
                    "published alias owns the native index after the list and original retire");
        }
    }

    private static void sharedInspection() {
        var otherSeparation = new AvoidanceSnapshot.Separation(.75, 2, 2, .125);
        var otherProjection = new AvoidanceSnapshot.Projection(new Vec3(0, 1, 0), 2e-8, 3e-8, 4e-8);
        try (var source = neighbors(
                 NeighborSnapshot.build(description(), List.of(actor(BODY, 0, true)), LIMITS));
             var first =
                 source.prepare(WORLD, SEPARATION, PROJECTION, BYTES).snapshot().orElseThrow()) {
            var before = first.inspect();
            try (var second = source.prepare(WORLD, otherSeparation, otherProjection, BYTES)
                                  .snapshot()
                                  .orElseThrow()) {
                var firstInfo = first.inspect();
                var secondInfo = second.inspect();
                require(
                    firstInfo.neighbors().equals(source.inspect()) &&
                        secondInfo.neighbors().equals(firstInfo.neighbors()) &&
                        firstInfo.neighbors().setupWork() > before.neighbors().setupWork() &&
                        firstInfo.separation().equals(SEPARATION) &&
                        firstInfo.projection().equals(PROJECTION) &&
                        secondInfo.separation().equals(otherSeparation) &&
                        secondInfo.projection().equals(otherProjection),
                    "independent settings read the same source metadata and cumulative setup work");
                source.close();
                second.close();
                require(first.inspect().equals(firstInfo) &&
                            secondInfo.neighbors().world().orElseThrow().equals(WORLD),
                        "native alias and detached public inspection survive source retirement");
            }
        }
    }
    private static NeighborSnapshot.Query query(Bounds bounds) {
        return new NeighborSnapshot.Query(POP, FRAME, 1, bounds, OptionalLong.empty());
    }
    private static void unchanged(NeighborSnapshot.QueryResult report, long[] actual,
                                  long[] expected, Status status, NeighborSnapshot.Detail detail) {
        require(report.status() == status && !report.published() &&
                    Arrays.equals(actual, expected) &&
                    report.indexResult().orElseThrow().detail() == detail,
                "atomic refusal " + report);
    }
    private static void composition() {
        var actors = new ArrayList<NeighborSnapshot.Actor>();
        for (int i = 0; i < 150; i++)
            actors.add(actor(i == 0 ? BODY : i, i - 75, true));
        try (var source = neighbors(NeighborSnapshot.build(description(), actors, LIMITS))) {
            require(source.inspect().statistics().actors() == 150 &&
                        source.inspect().statistics().nodes() > 1 &&
                        source.inspect().world().orElseThrow().equals(WORLD),
                    "real BVH");
            actors.clear();
            require(source.actor(149).orElseThrow().observation().body() == 149,
                    "immutable owned observations");
            var output = new long[160];
            Arrays.fill(output, -91);
            var result = source.query(query(bounds(0, 0, 0, 90)), output, QUERY);
            var nativeResult = result.indexResult().orElseThrow();
            require(result.status() == Status.READY && result.published() &&
                        nativeResult.count() == 150 && nativeResult.requiredCount() == 150 &&
                        output[150] == -91,
                    "all overlaps and untouched suffix " + result);
            var found = new HashSet<Long>();
            for (int i = 0; i < 150; i++)
                found.add(output[i]);
            require(found.size() == 150 && found.contains(0L) && found.contains(149L),
                    "local index identities, no distance order promised");
            var excluded = new NeighborSnapshot.Query(POP, FRAME, 1, bounds(0, 0, 0, 90),
                                                      OptionalLong.of(BODY));
            result = source.query(excluded, output, QUERY);
            require(result.indexResult().orElseThrow().count() == 149, "uint64 body exclusion");
            var edge = source.query(query(new Bounds(new Vec3(.3, -.3, -.3), new Vec3(.3, .3, .3))),
                                    output, QUERY);
            require(edge.status() == Status.READY && edge.indexResult().orElseThrow().count() >= 1,
                    "closed AABB touching boundary");
            require(source.actor(150).isEmpty(), "out of range inspection absent");
        }
        try (var empty = neighbors(NeighborSnapshot.build(description(), List.of(), LIMITS))) {
            var result = empty.query(query(bounds(0, 0, 0, 1)), new long[0], QUERY);
            require(result.status() == Status.READY &&
                        result.indexResult().orElseThrow().count() == 0,
                    "actual empty index");
            require(empty.inspect().world().isEmpty() &&
                        empty.prepare(WORLD, SEPARATION, PROJECTION, BYTES).report().status() ==
                            Status.INVALID,
                    "An empty index supplies no physical population");
        }
    }
    private static void contracts() {
        var list = List.of(actor(BODY, 0, true), actor(-1, 3, false));
        try (var source = neighbors(NeighborSnapshot.build(description(), list, LIMITS))) {
            var output = new long[] {71};
            var original = output.clone();
            unchanged(source.query(query(bounds(0, 0, 0, 10)), output, QUERY), output, original,
                      Status.MEMORY_LIMIT, NeighborSnapshot.Detail.OUTPUT_LIMIT);
            var stale = new NeighborSnapshot.Query(new Revision(POP.identity(), 4), FRAME, 1,
                                                   bounds(0, 0, 0, 10), OptionalLong.empty());
            unchanged(source.query(stale, output, QUERY), output, original, Status.STALE,
                      NeighborSnapshot.Detail.STALE);
            var frame = new NeighborSnapshot.Query(POP, new Revision(99, 2), 1, bounds(0, 0, 0, 10),
                                                   OptionalLong.empty());
            unchanged(source.query(frame, output, QUERY), output, original, Status.INVALID,
                      NeighborSnapshot.Detail.INCOMPATIBLE_FRAME);
            unchanged(source.query(query(bounds(150, 0, 0, 1)), output, QUERY), output, original,
                      Status.MISSING_DATA, NeighborSnapshot.Detail.MISSING_COVERAGE);
            var expired = new NeighborSnapshot.Query(POP, FRAME, 3, bounds(0, 0, 0, 10),
                                                     OptionalLong.empty());
            unchanged(source.query(expired, output, QUERY), output, original, Status.STALE,
                      NeighborSnapshot.Detail.STALE);
            require(source.actor(1).orElseThrow().knowledge() ==
                            NeighborSnapshot.Knowledge.POSITION_ONLY &&
                        source.actor(1).orElseThrow().reciprocalPolicy().isEmpty(),
                    "unknown is not cooperative or known velocity");
        }
        try (var source =
                 neighbors(NeighborSnapshot.build(description(Optional.empty()), list, LIMITS))) {
            var prepared = source.prepare(WORLD, SEPARATION, PROJECTION, BYTES);
            require(prepared.report().detail() == NeighborSnapshot.Detail.MISSING_COVERAGE &&
                        prepared.snapshot().isEmpty(),
                    "missing coverage never empty space");
        }
        var duplicate = NeighborSnapshot.build(
            description(), List.of(actor(1, 0, true), actor(1, 2, true)), LIMITS);
        require(duplicate.report().detail() == NeighborSnapshot.Detail.DUPLICATE_BODY &&
                    duplicate.snapshot().isEmpty(),
                "native duplicate detection");
        var base = actor(3, 0, false);
        var forged = new NeighborSnapshot.Actor(base.observation(), base.envelope(),
                                                base.knowledge(), Optional.of(new Revision(4, 1)));
        require(NeighborSnapshot.build(description(), List.of(forged), LIMITS).report().status() ==
                    Status.INVALID,
                "unknown velocity cannot advertise reciprocity");
        var observed = base.observation();
        var nextWorld = new Revision(WORLD.identity(), WORLD.revision() + 1);
        var foreign = new NeighborSnapshot.Actor(
            new Observation(observed.body(), nextWorld, observed.version(), observed.time(),
                            observed.state(), observed.owner()),
            base.envelope(), base.knowledge(), base.reciprocalPolicy());
        try (var current = neighbors(NeighborSnapshot.build(description(), list, LIMITS));
             var mixed = neighbors(NeighborSnapshot.build(
                 description(), List.of(list.getFirst(), foreign), LIMITS))) {
            require(mixed.inspect().world().isEmpty(),
                    "Mixed observations publish no common epoch");
            for (var source : List.of(current, mixed)) {
                var before = source.inspect().setupWork();
                var refusal = source.prepare(nextWorld, SEPARATION, PROJECTION, BYTES);
                require(refusal.report().status() == Status.STALE && refusal.report().work() == 0 &&
                            refusal.report().totalSetupWork() == before &&
                            refusal.snapshot().isEmpty(),
                        "A different or mixed world cannot supply a physical population");
            }
        }
    }
    private static void ownership() throws Exception {
        var source =
            neighbors(NeighborSnapshot.build(description(), List.of(actor(BODY, 0, true)), LIMITS));
        var shared = neighbors(source.share(BYTES));
        var population = prepared(source.prepare(WORLD, SEPARATION, PROJECTION, BYTES));
        source.close();
        require(shared.actor(0).orElseThrow().observation().body() == BODY,
                "The public read alias survives the original owner");
        shared.close();
        var second = prepared(population.share(BYTES));
        population.close();
        require(second.inspect().neighbors().statistics().actors() == 1 &&
                    second.inspect().neighbors().description().revision().equals(POP),
                "prepared captures source and PMR after raw facade closes");
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    second.inspect();
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() instanceof WrongThreadException, "Java Thread confinement");
        second.close();
        expect(IllegalStateException.class, second::inspect);
        var virtual = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var index = neighbors(NeighborSnapshot.build(
                         description(), List.of(actor(BODY, 0, true)), LIMITS));
                     var p = prepared(index.prepare(WORLD, SEPARATION, PROJECTION, BYTES))) {
                    Thread.sleep(1);
                    var info = p.inspect();
                    require(info.separation().equals(SEPARATION) &&
                                info.projection().equals(PROJECTION),
                            "virtual owner snapshot");
                } catch (Throwable error) {
                    virtual.set(error);
                }
            })
            .join();
        require(virtual.get() == null, "virtual native owner " + virtual.get());
    }
    private static void resources() {
        var actors = List.of(actor(BODY, 0, true));
        for (var limits :
             List.of(new NeighborSnapshot.Limits(0, BYTES, BYTES, 8, 1, BYTES, BYTES),
                     new NeighborSnapshot.Limits(WORK, 0, BYTES, 8, 1, BYTES, BYTES),
                     new NeighborSnapshot.Limits(WORK, BYTES, 0, 8, 1, BYTES, BYTES),
                     new NeighborSnapshot.Limits(WORK, BYTES, BYTES, 0, 1, BYTES, BYTES),
                     new NeighborSnapshot.Limits(WORK, BYTES, BYTES, 8, 1, 0, BYTES),
                     new NeighborSnapshot.Limits(WORK, BYTES, BYTES, 8, 1, BYTES, 0))) {
            var refused = NeighborSnapshot.build(description(), actors, limits);
            require(refused.snapshot().isEmpty() &&
                        (refused.report().status() == Status.WORK_LIMIT ||
                         refused.report().status() == Status.MEMORY_LIMIT),
                    "bounded setup " + refused.report());
        }
        long exact;
        try (var source = neighbors(NeighborSnapshot.build(description(), actors, LIMITS))) {
            exact = source.inspect().setupWork();
            var output = new long[] {73};
            for (var limits : List.of(new NeighborSnapshot.QueryLimits(0, BYTES),
                                      new NeighborSnapshot.QueryLimits(WORK, 0))) {
                var refusal = source.query(query(bounds(0, 0, 0, 1)), output, limits);
                require(!refusal.published() && output[0] == 73 && refusal.indexResult().isEmpty(),
                        "query preflight cannot publish or invent measurement");
            }
            var measured = source.query(query(bounds(0, 0, 0, 1)), output, QUERY);
            long exactQuery = 2 + measured.indexResult().orElseThrow().statistics().work();
            output[0] = 73;
            var conversionRefusal =
                source.query(query(bounds(0, 0, 0, 1)), output,
                             new NeighborSnapshot.QueryLimits(exactQuery, BYTES));
            require(conversionRefusal.status() == Status.WORK_LIMIT &&
                        !conversionRefusal.published() && output[0] == 73 &&
                        conversionRefusal.indexResult().orElseThrow().detail() ==
                            NeighborSnapshot.Detail.READY,
                    "post-query conversion refuses atomically without rewriting native result");
            require(source.inspect().setupWork() == exact,
                    "read grants do not debit or reset setup");
            var refused = source.prepare(WORLD, new AvoidanceSnapshot.Separation(1, 1, .01, 0),
                                         PROJECTION, BYTES);
            require(refused.report().status() == Status.INVALID, "native radius settings");
        }
        try (var source = neighbors(NeighborSnapshot.build(
                 description(), actors,
                 new NeighborSnapshot.Limits(exact, BYTES, BYTES, 512, 8, BYTES, BYTES)))) {
            require(source.prepare(WORLD, SEPARATION, PROJECTION, BYTES).report().status() ==
                        Status.WORK_LIMIT,
                    "setup grant is exact and cumulative");
            try (var share = neighbors(source.share(BYTES))) {
                require(share.prepare(WORLD, SEPARATION, PROJECTION, BYTES).report().status() ==
                                Status.WORK_LIMIT &&
                            share.inspect().setupWork() == exact,
                        "sharing cannot renew exhausted setup grant");
            }
        }
    }
    private static void consumers() {
        for (boolean blocked : List.of(false, true)) {
            var actorList = List.of(snapshotActor(BODY, 0, true),
                                    snapshotActor(-1, blocked ? .4 : 20, false));
            var population = snapshotOwner(snapshot(WORLD, actorList, SNAPSHOT_LIMITS));
            try (population; var registry = JniSteeringExecutionContract.registry();
                 var profile = JniSteeringExecutionContract.profile(Optional.empty(), true);
                 var model = JniSteeringExecutionContract.model()) {
                var driver = JniSteeringExecutionContract.driver(false);
                var input = JniSteeringExecutionContract.direct("rgn.seek", driver.current);
                var built = NativeSteeringExecution.create(
                    profile, registry, model, new JniSteeringExecutionContract.World(),
                    new NativeSteeringExecution.Attempt(driver.current, 1, EXECUTION,
                                                        Optional.empty(), input),
                    new NativeSteeringExecution.Limits(WORK, BYTES, BYTES),
                    new NativeInputs.Limits(16, 4096, BYTES, BYTES),
                    new NativeAvoidance.Independent(population, 0, true, Optional.empty()));
                if (blocked)
                    require(built.execution().isEmpty() &&
                                built.report().status() == Status.UNSUPPORTED &&
                                built.report().preparation().orElseThrow().refusal() ==
                                    MovementRefusal.COVERAGE,
                            "independent overlapping body lacks a separation certificate " +
                                built.report());
                else
                    try (var execution = JniSteeringExecutionContract.owner(built)) {
                        population.close();
                        JniExecutionContract.begin(execution, driver);
                        JniExecutionContract.finish(execution, driver);
                        require(driver.effects > 1, "real motion after borrowed population closes");
                    }
            }
        }
    }
    static NativePopulation refreshed(Observation self) {
        var peer = actor(-1, 20, false);
        var observed = new Observation(peer.observation().body(), WORLD, 1, self.time(),
                                       peer.observation().state(), Optional.empty());
        var current = new NeighborSnapshot.Actor(
            self, bounds(self.state().position().x(), 0, 0, .3),
            NeighborSnapshot.Knowledge.LINEAR_VELOCITY, Optional.empty());
        var next = new NeighborSnapshot.Actor(observed, peer.envelope(), peer.knowledge(),
                                              Optional.empty());
        var info =
            new NeighborSnapshot.Description(new Revision(POP.identity(), 4), FRAME, self.time(),
                                             self.time() + 2, description().coverage());
        try (var source = neighbors(NeighborSnapshot.build(info, List.of(current, next), LIMITS))) {
            return prepared(source.prepare(WORLD, SEPARATION, PROJECTION, BYTES));
        }
    }
    private static void continuation() {
        var source = neighbors(NeighborSnapshot.build(
            description(), List.of(actor(BODY, 0, true), actor(-1, 20, false)), LIMITS));
        try (source;
             var population = prepared(source.prepare(WORLD, SEPARATION, PROJECTION, BYTES));
             var registry = JniSteeringExecutionContract.registry();
             var profile = JniSteeringExecutionContract.profile(Optional.empty(), true);
             var model = JniSteeringExecutionContract.model()) {
            var driver = JniSteeringExecutionContract.driver(false);
            var inputs = new NativeInputs.Limits(16, 4096, BYTES, BYTES);
            var built = NativeSteeringExecution.create(
                profile, registry, model, new JniSteeringExecutionContract.World(),
                new NativeSteeringExecution.Attempt(
                    driver.current, 1, EXECUTION, Optional.of(new Revision(800, 1)),
                    JniSteeringExecutionContract.direct("rgn.seek", driver.current)),
                new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), inputs,
                new NativeAvoidance.Independent(population, 0, true, Optional.empty()));
            try (var execution = JniSteeringExecutionContract.owner(built)) {
                JniExecutionContract.begin(execution, driver);
                for (int i = 0; execution.frontier().isEmpty() && i < 8; i++) {
                    var command =
                        JniExecutionContract.command(execution.propose(driver.current, .25));
                    execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
                }
                var confirmed = execution.frontier().orElseThrow();
                var before = execution.resources().work();
                try (var current = refreshed(confirmed)) {
                    var next = execution.continueWith(
                        model,
                        new NativeSteeringExecution.Next(
                            confirmed, 1, Optional.empty(),
                            JniSteeringExecutionContract.direct("rgn.seek", confirmed)),
                        inputs,
                        new NativeAvoidance.Independent(current, 0, true, Optional.empty()));
                    require(next.report().status() == Status.READY && next.report().committed() &&
                                next.report().totalWork() > before,
                            "actual refreshed population continuation " + next.report());
                    current.close();
                    var transition = JniExecutionContract.command(next.outcome());
                    execution.acknowledge(
                        JniExecutionContract.apply(execution, driver, transition));
                    JniExecutionContract.finish(execution, driver);
                }
            }
        }
    }
    private static void velocityPlane() {
        try (var source = neighbors(NeighborSnapshot.build(
                 description(), List.of(actor(BODY, 0, true), actor(-1, 20, false)), LIMITS));
             var population = prepared(source.prepare(WORLD, SEPARATION, PROJECTION, BYTES));
             var registry = JniSteeringExecutionContract.registry();
             var profile = JniSteeringExecutionContract.profile(Optional.empty(), true);
             var model = JniSteeringExecutionContract.model()) {
            var driver = JniSteeringExecutionContract.driver(false);
            var built = NativeSteeringExecution.create(
                profile, registry, model, new JniSteeringExecutionContract.World(),
                new NativeSteeringExecution.Attempt(
                    driver.current, 1, EXECUTION, Optional.empty(),
                    JniSteeringExecutionContract.direct("rgn.seek", driver.current)),
                new NativeSteeringExecution.Limits(WORK, BYTES, BYTES),
                new NativeInputs.Limits(16, 4096, BYTES, BYTES),
                new NativeAvoidance.Independent(
                    population, 0, true,
                    Optional.of(new NativeAvoidance.VelocityPlane(new Vec3(1, 0, 0), 0, 0))));
            try (var execution = JniSteeringExecutionContract.owner(built)) {
                require(built.report()
                                .preparation()
                                .orElseThrow()
                                .avoidedVelocity()
                                .orElseThrow()
                                .x() == 0,
                        "native projection retains literal zero residual plane");
                JniExecutionContract.begin(execution, driver);
                JniExecutionContract.finish(execution, driver);
                require(driver.current.state().position().equals(ZERO),
                        "host actually applies the plane-constrained phase");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> {
            contracts();
            snapshotContracts();
        }
        case "ownership" -> {
            ownership();
            snapshotOwnership();
            sharedInspection();
        }
        case "resources" -> {
            resources();
            snapshotResources();
        }
        case "consumers" -> {
            consumers();
            continuation();
            velocityPlane();
        }
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI population " + category + " passed");
    }
}
