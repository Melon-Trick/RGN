// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.RegionalRouteContract.DetailKind;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalStreaming;
import rgn.navigation.regional.RegionalStreaming.Capacity;
import rgn.navigation.regional.RegionalStreaming.Construction;
import rgn.navigation.regional.RegionalStreaming.FrameLimits;
import rgn.navigation.regional.RegionalStreaming.Freshness;
import rgn.navigation.regional.RegionalStreaming.GeometryLimits;
import rgn.navigation.regional.RegionalStreaming.Key;
import rgn.navigation.regional.RegionalStreaming.Limits;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchStrategy;
import rgn.movement.MovementValidator;
import rgn.support.Revision;
import rgn.support.Status;

public final class RegionalStreamingContract {
    private static final long BYTES = 1 << 20, WORK = 1 << 20;
    private static final Revision WORLD = RegionalRouteContract.WORLD;
    private static final Revision CONSTRUCTION = new Revision(301, 1);
    private static final GeometryLimits GEOMETRY = new GeometryLimits(BYTES, BYTES, 4096);

    private static void require(boolean condition, String context) {
        if (!condition)
            throw new AssertionError(context);
    }

    private static Limits limits(int entries, int observations, long stableFrames) {
        return new Limits(new Capacity(entries, observations, 4, 4, 3, 2, 4 * BYTES, 65536),
                          WORK, BYTES, 4096, stableFrames);
    }

    private static Key key(long identity) { return key(new Revision(identity, 1)); }
    private static Key key(Revision region) {
        return new Key(WORLD, region, CONSTRUCTION, region.identity() == 101 ? Domain.VOLUME
                                                                           : Domain.GROUND);
    }

    private static DetailKind kind(Key key) {
        return key.domain() == Domain.GROUND ? DetailKind.GROUND : DetailKind.VOLUME;
    }

    private static Freshness stable(Key key, long work) {
        return new Freshness(Status.READY, Optional.empty(), 1);
    }

    private static Construction construct(Key key, Thread owner, AtomicInteger calls) {
        require(Thread.currentThread() != owner, "construction leaves the owner thread");
        calls.incrementAndGet();
        var source = RegionalRouteContract.nativeRegion(key.region(), kind(key)).region().source();
        var geometry = switch (source) {
            case RegionalGeometry.Ground ground ->
                new RegionalStreaming.Ground(ground.mesh(), GEOMETRY);
            case RegionalGeometry.Volume volume ->
                new RegionalStreaming.Volume(volume.domain(), (bounds, work) -> {
                    require(Thread.currentThread() != owner, "classification stays on its worker");
                    return volume.classifier().classify(bounds, work);
                }, GEOMETRY);
        };
        return new Construction(Status.READY, geometry, 1);
    }

    private static RegionalStreaming.Observation awaiting(Key key, Key... corridor) {
        return new RegionalStreaming.Observation(Optional.of(key), List.of(corridor));
    }

    private static FrameLimits frame(long number, int submissions, int completions) {
        return new FrameLimits(number, WORK, submissions, completions);
    }

    private static boolean run(RegionalStreaming stream, ExecutorService workers) throws Exception {
        return workers.submit(stream::runOne).get(10, TimeUnit.SECONDS);
    }

    private static void frames() throws Exception {
        var owner = Thread.currentThread();
        var calls = new AtomicInteger();
        var running = new CountDownLatch(2);
        var finish = new CountDownLatch(1);
        try (var workers = Executors.newFixedThreadPool(2);
             var stream = RegionalStreaming.open(limits(3, 3, 0), (key, work) -> {
                 require(Thread.currentThread() == owner, "revision check stays on owner");
                 return stable(key, work);
             }, (key, bytes, work) -> {
                 running.countDown();
                 try {
                     require(finish.await(10, TimeUnit.SECONDS), "worker released by owner");
                 } catch (InterruptedException failure) {
                     Thread.currentThread().interrupt();
                     throw new IllegalStateException(failure);
                 }
                 return construct(key, owner, calls);
             })) {
            var observations = List.of(awaiting(key(100), key(101)), awaiting(key(100)));
            var queued = stream.advance(observations, frame(1, 2, 2));
            require(queued.status() == Status.READY && queued.progress().coalesced() == 1 &&
                        queued.progress().submitted() == 2 && queued.progress().inFlight() == 2 &&
                        queued.progress().published() == 0 && calls.get() == 0 &&
                        queued.residence().reservedBytes() >= 2 * BYTES,
                    "one queue defers duplicate and prefetched work under the owner cap");
            try {
                stream.runOne();
                throw new AssertionError("owner executed geometry");
            } catch (WrongThreadException expected) {
                require(calls.get() == 0, "owner-side execution has no effects");
            }
            var ground = workers.submit(stream::runOne);
            var volume = workers.submit(stream::runOne);
            try {
                require(running.await(10, TimeUnit.SECONDS), "both workers start concurrently");
                var pending = stream.advance(observations, frame(2, 0, 1));
                require(pending.progress().inFlight() == 2 && pending.progress().published() == 0,
                        "the owner can advance while both host workers are still busy");
            } finally {
                finish.countDown();
            }
            require(ground.get(10, TimeUnit.SECONDS) && volume.get(10, TimeUnit.SECONDS),
                    "both immutable snapshots can be constructed");
            var partial = stream.advance(observations, frame(3, 0, 1));
            require(partial.progress().published() == 1 && partial.residence().reservedBytes() >= BYTES,
                    "one completion is published while the other retains its reservation");
            var warm = stream.advance(observations, frame(4, 2, 1));
            require(warm.progress().published() == 1 && warm.progress().resident() == 2 &&
                        warm.progress().submitted() == 0 && warm.residence().reservedBytes() == 0 &&
                        warm.residence().peakBytes() <= 4 * BYTES && calls.get() == 2,
                    "both immutable details are reused");
        }
    }

    private static void revisions() throws Exception {
        var current = new AtomicReference<>(key(101));
        var owner = Thread.currentThread();
        var calls = new AtomicInteger();
        try (var workers = Executors.newSingleThreadExecutor();
             var stream = RegionalStreaming.open(limits(2, 2, 2), (key, work) ->
                 !key.equals(current.get()) ? new Freshness(Status.STALE, Optional.empty(), 1)
                 : new Freshness(Status.READY, key.region().revision() == 1 ? Optional.empty()
                                                                            : Optional.of(2L), 1),
                 (key, bytes, work) -> construct(key, owner, calls))) {
            var retired = current.get();
            require(stream.advance(List.of(awaiting(retired)), frame(1, 1, 1))
                        .progress().submitted() == 1 && run(stream, workers), "one completed old key");
            current.set(key(new Revision(101, 2)));
            var observations = List.of(awaiting(retired), awaiting(current.get()));
            var edited = stream.advance(observations, frame(2, 1, 1));
            require(edited.progress().stale() == 1 && edited.progress().stabilizing() == 1 &&
                        edited.progress().discarded() == 1 && edited.progress().submitted() == 0 &&
                        edited.residence().reservedBytes() == 0,
                    "retired completion cannot publish and the current key waits to stabilize");
            require(stream.advance(observations, frame(3, 1, 1)).progress().submitted() == 0 &&
                        stream.advance(observations, frame(4, 1, 1)).progress().submitted() == 1 &&
                        run(stream, workers), "configured quiet window controls construction");
            var fresh = stream.advance(observations, frame(5, 1, 1));
            require(fresh.progress().published() == 1 && calls.get() == 2,
                    "only the current revision becomes resident");
        }
    }

    private static void resources() throws Exception {
        var poison = new IllegalArgumentException("host construction refused");
        var observations = List.of(awaiting(key(100)));
        try (var workers = Executors.newSingleThreadExecutor();
             var stream = RegionalStreaming.open(limits(1, 1, 0),
                 RegionalStreamingContract::stable, (key, bytes, work) -> { throw poison; })) {
            require(stream.advance(List.of(awaiting(key(100)), awaiting(key(101))), frame(1, 1, 1))
                        .status() == Status.MEMORY_LIMIT &&
                        stream.advance(observations, new FrameLimits(1, 0, 1, 1))
                            .status() == Status.WORK_LIMIT && !run(stream, workers),
                    "bounded translation refuses before admitting a partial frame");
            require(stream.advance(observations, frame(2, 1, 1)).progress().submitted() == 1,
                    "one job is reserved");
            try {
                run(stream, workers);
                throw new AssertionError("lost worker exception");
            } catch (ExecutionException failure) {
                require(failure.getCause() == poison, "worker receives original exception");
            }
            var refused = stream.advance(observations, frame(3, 0, 1));
            require(refused.status() == Status.CALLBACK_FAILURE &&
                        refused.refusedKey().orElseThrow().equals(key(100)) &&
                        refused.residence().reservedBytes() == 0,
                    "owner receives the same ticket's refusal and recovers its envelope");
            require(stream.advance(observations, frame(4, 1, 1)).progress().submitted() == 1,
                    "new attempt uses the existing limits");
            stream.close();
            require(!run(stream, workers), "retirement discards queued work");
        }
    }

    private static Observation mixed(Path library, RegionalStreaming stream,
                                     RegionalGeometry.Provider provider) throws Exception {
        var window = new Revision(302, 1);
        var nextWindow = new Revision(302, 2);
        var input = new RegionalRoute.Input(new Revision(3, 1), 0, 2, 4, SearchStrategy.A_STAR,
            true, new RegionalRoute.Limits(4096, 32, 32, 1 << 18, 2, 128, 4096));
        MovementValidator validator =
            (body, phase, bounds, work) -> new MovementValidator.Validation(Status.READY, 1);
        try (var world = RegionalWorld.open(library, WORLD, RegionalRouteContract.REST, validator, 4 * BYTES);
             var route = RegionalRoute.open(library, input, new RegionalRouteContract.Host(false, false, 0, 2));
             var workers = Executors.newSingleThreadExecutor()) {
            require(RegionalRouteContract.finish(route).status() == Status.READY, "covered guide");
            if (stream != null) {
                try (var unexpected = route.refineGeometry(0,
                         RegionalRouteContract.geometryInput(window, BYTES), provider, world)) {
                    throw new AssertionError("cold plan bypassed its cache");
                } catch (PlanningException failure) {
                    require(failure.report().status() == Status.MISSING_DATA &&
                                failure.missingRegion().orElseThrow().equals(key(100).region()),
                            "cold guide exposes its exact requested detail");
                }
                var observations = List.of(awaiting(key(100), key(101), key(102)));
                require(stream.advance(observations, frame(1, 3, 3)).progress().submitted() == 3,
                        "one requested region and two corridor details");
                for (int job = 0; job < 3; ++job)
                    require(run(stream, workers), "host services the accepted job");
                require(stream.advance(observations, frame(2, 0, 3)).progress().published() == 3,
                        "all three revisions are visible");
            }
            try (var first = route.refineGeometry(0, RegionalRouteContract.geometryInput(window, BYTES),
                       provider, world);
                 var second = route.refineGeometry(1, RegionalRouteContract.geometryInput(nextWindow, BYTES),
                       provider, world)) {
                require(RegionalRouteContract.prepare(first.plan()).status() == Status.READY &&
                            RegionalRouteContract.prepare(second.plan()).status() == Status.READY,
                        "both mixed windows prepare through the existing DSL");
                var execution = first.plan().admit(new Revision(303, 1));
                require(execution.stageRegional(second.plan(), new Revision(304, 1), 2 * BYTES)
                            == Status.READY, "one authority stages its successor");
                if (stream != null) {
                    var pressure = stream.advance(List.of(awaiting(key(103))), frame(3, 1, 1));
                    require(pressure.status() == Status.MEMORY_LIMIT &&
                                pressure.refusedKey().orElseThrow().equals(key(103)),
                            "live mixed windows keep the three borrowed details pinned");
                    stream.close();
                }
                var driver = new ExecutionDriver(4, WORLD, RegionalRouteContract.tileState(.5, DetailKind.GROUND));
                for (int step = 0; step < 80 && execution.report().phase() != Phase.COMPLETED; ++step) {
                    var proposal = execution.propose(driver.current, .25);
                    var command = proposal.command().orElseThrow(() ->
                        new AssertionError("Mixed host has no command at " + driver.current + " " + proposal));
                    execution.acknowledge(driver.apply(
                        command, ExecutionDriver.references(execution, command), state -> {
                            double x = state.position().x();
                            var support = x < 2 || x >= 4 ? OptionalLong.of(7) : OptionalLong.empty();
                            return new State(state.position(), state.velocity(), support, state.hostState());
                        }));
                }
                require(execution.report().phase() == Phase.COMPLETED &&
                            execution.regionalResidentBytes() == 0 &&
                            driver.current.owner().isEmpty() &&
                            Math.abs(driver.current.state().position().x() - 4.5) < .001 &&
                            driver.current.state().support().equals(OptionalLong.of(7)),
                        "the original owner reaches the same observed Ground destination");
                return driver.current;
            }
        }
    }

    public static void main(String[] arguments) throws Exception {
        var library = Path.of(arguments[0]);
        NativeLibrary.load(library);
        switch (arguments[arguments.length - 1]) {
            case "frames" -> frames();
            case "revisions" -> revisions();
            case "resources" -> resources();
            case "mixed" -> {
                RegionalGeometry.Provider source = (revision, bytes, work) ->
                    RegionalRouteContract.nativeRegion(revision, kind(key(revision)));
                var baseline = mixed(library, null, source);
                var owner = Thread.currentThread();
                var calls = new AtomicInteger();
                try (var stream = RegionalStreaming.open(limits(3, 3, 0),
                         RegionalStreamingContract::stable,
                         (key, bytes, work) -> construct(key, owner, calls))) {
                    var arrival = mixed(library, stream, stream.residentProvider(source,
                                        RegionalStreamingContract::key));
                    require(arrival.state().equals(baseline.state()) &&
                                arrival.time() == baseline.time() && calls.get() == 3,
                            "synchronous and streamed mixed paths have identical results");
                }
            }
            default -> throw new IllegalArgumentException("Unknown regional streaming case");
        }
        System.out.println("JNI regional streaming " + arguments[arguments.length - 1] + " passed");
    }
}
