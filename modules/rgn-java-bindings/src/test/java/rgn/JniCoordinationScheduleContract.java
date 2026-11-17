// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.BiFunction;
import rgn.coordination.CoordinationSchedule;
import rgn.coordination.CoordinationSchedule.Check;
import rgn.coordination.CoordinationSchedule.Limits;
import rgn.coordination.CoordinationSchedule.Route;
import rgn.coordination.CoordinationSchedule.Settings;
import rgn.coordination.CoordinationSchedule.Slot;
import rgn.geometry.Vec3;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.State;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.Phase;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchStrategy;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

public final class JniCoordinationScheduleContract {
    private static final long WORK = 100_000, BYTES = 1 << 18;
    private static final Revision CALENDAR = new Revision(-7, 4), MODEL = new Revision(8, 1);
    private static final Settings SERIAL =
        new Settings(4, .5, 0, 2, 4, false, false, new long[0], 0);
    private static final SearchQuery.Limits SEARCH = new SearchQuery.Limits(64, 64, BYTES);
    private static final Limits LIMITS = new Limits(WORK, BYTES, BYTES, BYTES, 16, SEARCH);
    private static final SearchStrategy A_STAR = SearchStrategy.A_STAR;
    static final String HOST_STRATEGY = "host.calendar";
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final List<Route> TWO = List.of(route(-3, 0), route(5, 4));

    private static final class World implements CoordinationSchedule.World {
        Revision revision = new Revision(11, 1);
        Availability exhaustion = Availability.READY;
        BiFunction<Slot, QueryContext, Check> proof = (slot, context) -> allowed(true);
        int calls, revisions;
        @Override
        public Revision revision() {
            ++revisions;
            return revision;
        }
        @Override
        public Availability exhaustion() {
            return exhaustion;
        }
        @Override
        public Check check(Slot slot, QueryContext context) {
            ++calls;
            return proof.apply(slot, context);
        }
    }

    private static void require(boolean condition, String reason) {
        if (!condition)
            throw new AssertionError(reason);
    }
    private static Check allowed(boolean value) { return new Check(Availability.READY, value); }
    private static State state(double x) {
        return new State(new Vec3(x, 0, 0), ZERO, OptionalLong.empty(), 0);
    }
    private static Route route(long body, double x) {
        return new Route(body, List.of(state(x), state(x + 1)), List.of(MODEL),
                         List.of(MODEL, MODEL));
    }
    private static CoordinationSchedule open(World world, List<Route> routes, Settings settings,
                                             SearchStrategy strategy, Limits limits) {
        var build = CoordinationSchedule.open(world, CALENDAR, routes, settings, strategy, limits);
        require(build.status() == Availability.READY, build.toString());
        return build.schedule().orElseThrow();
    }

    static SearchRegistry registered(DelegatingSearchFixture factory) {
        var registry = SearchRegistry
                           .create(new SearchRegistry.Limits(1, 64, WORK, BYTES, BYTES, 1),
                                   new SearchRegistry.DelegationLimits(1, 1, 64))
                           .registry()
                           .orElseThrow();
        require(registry.add(HOST_STRATEGY, factory).status() == Status.READY,
                "register calendar strategy");
        return registry;
    }

    private static CoordinationSchedule.Build openNamed(World world, String key,
                                                        SearchRegistry registry, Limits limits) {
        return CoordinationSchedule.open(world, CALENDAR, TWO, SERIAL, key, registry, limits);
    }
    private static void found(CoordinationSchedule query, long steps, double cost) {
        var search = query.advance(64);
        require(search.phase() == Phase.FOUND && search.pathSize() == steps &&
                    search.cost() == cost && search.revision().equals(CALENDAR),
                search.toString());
    }

    private static void composition() {
        for (var strategy : SearchStrategy.values()) {
            var world = new World();
            world.proof = (slot, context) -> {
                require(context.consume(1), "same work credit available");
                return allowed(slot.index() != 0 || (!slot.moving()[0] && !slot.moving()[1]));
            };
            try (var query = open(world, TWO, SERIAL, strategy, LIMITS)) {
                require(query.advance(1).phase() == Phase.IN_PROGRESS, "expansions are sliced");
                found(query, 4, 3);
                require(query.select() == Availability.READY, "select native output");
                var first = query.slot(0).slot().orElseThrow();
                require(first.begin() == 4 && first.end() == 4.5 && first.index() == 0 &&
                            !first.moving()[0] && !first.moving()[1],
                        "forced hold");
                first.progress()[0] = 111;
                require(query.slot(0).slot().orElseThrow().progress()[0] == 0, "detached output");
                var middle = query.slot(1).slot().orElseThrow();
                var last = query.slot(2).slot().orElseThrow();
                require(middle.moving()[0] != middle.moving()[1] &&
                            last.moving()[0] != last.moving()[1] &&
                            middle.moving()[0] == last.moving()[1],
                        "native serialized progress");
                require(query.read().statistics().residentBytes() == 0 && world.calls > 0,
                        "selected owner releases the frontier");
            }
        }
        var factory = new DelegatingSearchFixture();
        factory.key = "rgn.dijkstra";
        try (var registry = registered(factory);
             var query =
                 openNamed(new World(), HOST_STRATEGY, registry, LIMITS).schedule().orElseThrow()) {
            require(factory.created == 1 && registry.inspect().liveJavaQueries() == 1,
                    "calendar owns the chosen query");
            try {
                registry.close();
                throw new AssertionError("calendar lost the active factory");
            } catch (SearchException expected) {
                require(expected.status() == Status.AUTHORITY_UNRESOLVED,
                        "active factory pins its registry");
            }
            found(query, 3, 2);
            require(query.select() == Availability.READY && factory.closed == 1 &&
                        factory.advanced > 0 && factory.copied == 1,
                    "selection copies the delegated path and retires its query");
            registry.close();
            require(query.slot(0).status() == Availability.READY &&
                        query.slot(1).status() == Availability.READY,
                    "copies remain available after closing the registry");
        }
    }

    private static void contracts() {
        var factory = new DelegatingSearchFixture();
        try (var registry = registered(factory)) {
            var named = new World();
            for (var key : List.of("", "host.missing")) {
                var rejected = openNamed(named, key, registry, LIMITS);
                var expected = key.isEmpty() ? Availability.INVALID : Availability.UNSUPPORTED;
                require(rejected.status() == expected && rejected.schedule().isEmpty(),
                        "invalid or unknown calendar strategy");
            }
            require(named.revisions == 0 && named.calls == 0 && factory.created == 0,
                    "key refused before world or factory callbacks");

            var cause = new IllegalStateException("calendar copy fault");
            factory.onCopy = (context, output) -> { throw cause; };
            try (var query =
                     openNamed(named, HOST_STRATEGY, registry, LIMITS).schedule().orElseThrow()) {
                found(query, 3, 2);
                try {
                    query.select();
                    throw new AssertionError("failing strategy published a path");
                } catch (IllegalStateException failure) {
                    require(failure == cause, "original strategy callback exception");
                }
                require(query.read().phase() == Phase.CALLBACK_FAILURE &&
                            query.select() == Availability.CALLBACK_FAILURE &&
                            query.slot(0).slot().isEmpty() && factory.copied == 1,
                        "copy failure is terminal and does not publish a slot");
            }
            require(factory.closed == 1, "failed calendar retires its query on close");
        }
        var bad = CoordinationSchedule.open(
            new World(), CALENDAR, List.of(TWO.getFirst(), TWO.getFirst()), SERIAL, A_STAR, LIMITS);
        require(bad.status() == Availability.INVALID && bad.schedule().isEmpty(), "duplicate body");
        var world = new World();
        world.proof = (slot, context) -> allowed(false);
        try (var query = open(world, TWO, SERIAL, A_STAR, LIMITS)) {
            require(query.advance(64).phase() == Phase.NO_PATH, "full exhausted horizon");
        }
        world.exhaustion = Availability.MISSING_DATA;
        try (var query = open(world, TWO, SERIAL, A_STAR, LIMITS)) {
            require(query.advance(64).phase() == Phase.MISSING_DATA, "partial world");
        }
        world.proof = (slot, context) -> allowed(true);
        try (var query = open(world, TWO, SERIAL, A_STAR, LIMITS)) {
            require(query.slot(0).status() == Availability.INVALID, "unselected path");
            found(query, 3, 2);
            require(query.select() == Availability.READY, "selected before revision change");
            require(query.slot(2).status() == Availability.INVALID, "index past selected path");
            world.revision = new Revision(11, 2);
            var stale = query.slot(0);
            require(stale.status() == Availability.STALE && stale.slot().isEmpty(), "stale output");
        }
        var alreadyThere = new Route(90, List.of(state(1)), List.of(), List.of(MODEL));
        try (var query = open(new World(), List.of(alreadyThere), SERIAL, A_STAR, LIMITS)) {
            found(query, 1, 0);
            require(query.select() == Availability.READY && query.slot(0).slot().isEmpty(),
                    "empty schedule has no physical slot");
        }
    }

    private static void ownership() throws InterruptedException {
        var world = new World();
        var routes = new ArrayList<>(TWO);
        var scope = new AtomicReference<QueryContext>();
        try (var query = open(world, routes, SERIAL, A_STAR, LIMITS)) {
            routes.clear();
            world.proof = (slot, context) -> {
                scope.set(context);
                try {
                    query.read();
                    throw new AssertionError("owner reentry");
                } catch (IllegalStateException expected) {
                    return allowed(true);
                }
            };
            found(query, 3, 2);
            try {
                scope.get().remainingWork();
                throw new AssertionError("callback borrow survived");
            } catch (IllegalStateException expected) {
                // Scoped real native grant expired at callback exit.
            }
            var failure = new AtomicReference<Throwable>();
            Thread
                .startVirtualThread(() -> {
                    try {
                        query.read();
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException, "wrong owner thread");
        }
        var cause = new IllegalArgumentException("world proof cause");
        world.proof = (slot, context) -> { throw cause; };
        try (var query = open(world, TWO, SERIAL, A_STAR, LIMITS)) {
            try {
                query.advance(64);
                throw new AssertionError("callback exception ignored");
            } catch (IllegalArgumentException error) {
                require(error == cause, "preserve first host cause");
            }
            require(query.read().phase() == Phase.CALLBACK_FAILURE,
                    "native terminal callback failure");
            final int calls = world.calls;
            require(query.advance(64).phase() == Phase.CALLBACK_FAILURE &&
                        query.select() == Availability.CALLBACK_FAILURE && world.calls == calls,
                    "terminal callback failure refuses without further dispatch");
        }
    }

    private static void resources() {
        var factory = new DelegatingSearchFixture();
        var namedWorld = new World();
        long keyBytes = HOST_STRATEGY.length();
        try (var registry = registered(factory)) {
            var memory = openNamed(namedWorld, HOST_STRATEGY, registry,
                                   new Limits(WORK, keyBytes - 1, BYTES, BYTES, 16, SEARCH));
            var work = openNamed(namedWorld, HOST_STRATEGY, registry,
                                 new Limits(2 * keyBytes - 1, BYTES, BYTES, BYTES, 16, SEARCH));
            require(memory.status() == Availability.MEMORY_LIMIT && memory.schedule().isEmpty() &&
                        work.status() == Availability.WORK_LIMIT && work.schedule().isEmpty() &&
                        memory.resources().storageBytes() == 0 &&
                        work.resources().storageBytes() == 0 && namedWorld.revisions == 0 &&
                        factory.created == 0,
                    "calendar key ingress is bounded before invoking either host");
        }
        long peak;
        long controls;
        long exact;
        try (var query = open(new World(), TWO, SERIAL, A_STAR, LIMITS)) {
            var setup = query.read().resources();
            peak = setup.peakStorageBytes();
            controls = setup.controlBytes();
            found(query, 3, 2);
            require(query.select() == Availability.READY, "measure original grant");
            exact = query.slot(0).resources().work();
        }
        var world = new World();
        try (var query = open(world, TWO, SERIAL, A_STAR,
                              new Limits(exact, BYTES, BYTES, controls, 16, SEARCH))) {
            found(query, 3, 2);
            require(query.select() == Availability.READY, "select at exact budget");
            var slot = query.slot(0);
            require(slot.status() == Availability.READY && slot.resources().work() == exact,
                    "exact cumulative work");
            require(query.slot(0).status() == Availability.WORK_LIMIT, "no renewed read grant");
        }
        var shortBuild =
            CoordinationSchedule.open(new World(), CALENDAR, TWO, SERIAL, A_STAR,
                                      new Limits(WORK, peak - 1, BYTES, controls, 16, SEARCH));
        require(shortBuild.status() == Availability.MEMORY_LIMIT &&
                    shortBuild.schedule().isEmpty() && shortBuild.resources().storageBytes() == 0,
                "bounded route capture");
        try (var query = open(new World(), TWO, SERIAL, A_STAR,
                              new Limits(WORK, BYTES, BYTES, controls, 2, SEARCH))) {
            found(query, 3, 2);
            require(query.select() == Availability.STATE_LIMIT && query.slot(0).slot().isEmpty(),
                    "full path must fit publication cap");
        }
        world.proof = (slot, context) -> {
            require(!context.consume(context.remainingWork() + 1), "proof grant exhausted");
            return null;
        };
        try (var query = open(world, TWO, SERIAL, A_STAR, LIMITS)) {
            require(query.advance(64).phase() == Phase.WORK_LIMIT,
                    "ignored work refusal still latches");
            require(query.select() == Availability.INVALID && query.slot(0).slot().isEmpty(),
                    "work refusal exposes no selected slot");
        }
        var capped = new World();
        try (var query = open(capped, TWO, SERIAL, A_STAR,
                              new Limits(WORK, BYTES, 0, controls, 16, SEARCH))) {
            require(query.advance(64).phase() == Phase.MEMORY_LIMIT && capped.calls == 0,
                    "proof payload refused before callback");
        }
    }

    private static void consumers() {
        var world = new World();
        world.proof = (slot, context) -> {
            var moving = slot.moving();
            return allowed(slot.index() == 0 ? moving[0] && moving[1] && !moving[2]
                                             : !moving[0] && !moving[1] && moving[2]);
        };
        var routes = List.of(TWO.get(0), TWO.get(1), route(10, 8));
        var masks = new long[] {3};
        var settings = new Settings(4, .5, 0, 3, 2, true, false, masks, 0);
        try (var query = open(world, routes, settings, A_STAR, LIMITS)) {
            masks[0] = 5;
            found(query, 3, 2);
            require(query.select() == Availability.READY, "qualified proposal set");
            var next = query.slot(1).slot().orElseThrow();
            require(next.progress()[0] == 1 && next.progress()[1] == 1 && next.progress()[2] == 0 &&
                        !next.moving()[0] && !next.moving()[1] && next.moving()[2],
                    "proper subgroup persisted in the selected path");
        }
    }

    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[args.length - 1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new AssertionError("Unknown coordination category");
        }
        System.out.println("PASS coordination schedule " + args[args.length - 1]);
    }
}
