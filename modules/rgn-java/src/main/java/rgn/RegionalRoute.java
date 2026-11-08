// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.GroundPlanner.Status;
import rgn.GroundPlanner.HostCallbacks;
import rgn.GroundHost.Validator;
import rgn.RegionalRefinement.Departure;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Strategy;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRegionalPlanReport;
import rgn.internal.ffm.RgnRegionalRouteReport;
import rgn.internal.ffm.RgnRegionalRouteStep;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSessionPathStep;

import static java.lang.foreign.ValueLayout.ADDRESS;

/** Owner-thread search and lookup of an abstract, revisable regional itinerary. */
public final class RegionalRoute implements AutoCloseable {
    public record Limits(long work, long maximumStates, long maximumQueuedEntries, long maximumSearchBytes,
                         long maximumEdgesPerExpansion, long maximumEdgeBytes, long maximumPathBytes) {
        public Limits {
            if (work < 0 || maximumStates < 0 || maximumQueuedEntries < 0 || maximumSearchBytes < 0
                || maximumEdgesPerExpansion < 0 || maximumEdgeBytes < 0 || maximumPathBytes < 0) {
                throw new IllegalArgumentException("Regional route limits must be nonnegative");
            }
        }
    }

    public record Input(Revision topology, long start, long goal, long body, Strategy strategy,
                        boolean complete, Limits limits) {}
    public record Edge(long target, long action, double cost, int priority) {}
    public record Anchor(Revision region, long local) {}
    public record Port(long departure, long arrival, Move movement) {}
    public record PortInfo(long departure, long arrival, Revision model, double duration) {}
    public record Evaluation(Status status, double heuristic, long work) {}
    public record Expansion(Status status, List<Edge> edges, long work) {}
    public record AnchorLookup(Status status, Anchor anchor, long work) {}
    public record PortLookup(Status status, Optional<Port> port, long work) {}
    public record Report(Status status, Revision topology, long pathSteps, long work,
                         long sourceCalls, long expansions, long peakSearchBytes, double cost) {}
    public record PathStep(long state, OptionalLong action) {}
    public record PathCopy(Status status, Report route, List<PathStep> path) {}
    public record Step(Anchor initial, Anchor terminal, Revision window, Optional<PortInfo> port) {}
    public record Resolution(Status status, Report route, Optional<Step> step) {}

    public interface Host {
        Evaluation evaluate(long state, long availableWork);
        /** READY promises every outgoing edge fits and is present. */
        Expansion expand(long state, long capacity, long availableWork);
        AnchorLookup anchor(long state, long availableWork);
        /** READY with an empty port denotes a valid step within one region. */
        PortLookup port(long from, long target, long action, long availableWork);
    }

    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final MemorySegment handle;
    private final RegionalRouteWire callbacks;
    private final MemorySegment reportBuffer;
    private final long maximumPathBytes;
    private boolean busy;
    private Report report;

    private RegionalRoute(Arena lifetime, MemorySegment handle, RegionalRouteWire callbacks,
                          MemorySegment reportBuffer, long maximumPathBytes, Report report) {
        this.lifetime = lifetime;
        this.handle = handle;
        this.callbacks = callbacks;
        this.reportBuffer = reportBuffer;
        this.maximumPathBytes = maximumPathBytes;
        this.report = report;
    }

    public static RegionalRoute open(Path library, Input input, Host host) throws IOException {
        GroundPlanner.loadLibrary(library);
        return open(input, host);
    }

    /** Open using the RGN library already loaded by a planner. */
    public static RegionalRoute open(Input input, Host host) {
        Objects.requireNonNull(host);
        var lifetime = Arena.ofConfined();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var callbacks = new RegionalRouteWire(host);
            var output = call.allocate(ADDRESS);
            var reportBuffer = RgnRegionalRouteReport.allocate(lifetime);
            var status = Status.fromWire(RgnNative.rgnRegionalRouteOpen(RegionalRouteWire.input(call, input),
                callbacks.host(call, lifetime), output, reportBuffer));
            handle = output.get(ADDRESS, 0);
            callbacks.checkFailure();
            if (status != Status.READY && status != Status.PLANNING) {
                throw new GroundPlanner.PlanningException(new GroundPlanner.Report(status,
                    RgnRegionalRouteReport.work(reportBuffer), 0, 0, 0), null);
            }
            var route = new RegionalRoute(lifetime, handle, callbacks, reportBuffer,
                input.limits().maximumPathBytes(), RegionalRouteWire.report(reportBuffer));
            transferred = true;
            return route;
        } finally {
            if (!transferred) {
                if (!handle.equals(MemorySegment.NULL)) {
                    RgnNative.rgnRegionalRouteDestroy(handle);
                }
                lifetime.close();
            }
        }
    }

    public Report report() {
        requireOpen();
        return report;
    }

    public Report advance(long expansions) {
        if (expansions < 0) {
            throw new IllegalArgumentException("Negative regional expansion limit");
        }
        enter();
        try {
            var status = Status.fromWire(RgnNative.rgnRegionalRouteAdvance(handle, expansions, reportBuffer));
            var updated = update();
            if (status != updated.status()) {
                throw new LinkageError("RGN regional report did not match its status " + status);
            }
            return updated;
        } finally {
            busy = false;
        }
    }

    public PathCopy copyPath() {
        enter();
        try (var call = Arena.ofConfined()) {
            long count = report.pathSteps();
            if (count < 0 || count > Integer.MAX_VALUE || count > maximumPathBytes / RgnSessionPathStep.sizeof()) {
                return new PathCopy(Status.MEMORY_LIMIT, report, List.of());
            }
            var output = count == 0 ? MemorySegment.NULL : RgnSessionPathStep.allocateArray(count, call);
            var status = Status.fromWire(RgnNative.rgnRegionalRouteCopy(handle, output, count, reportBuffer));
            update();
            if (status != Status.READY) {
                return new PathCopy(status, report, List.of());
            }
            // P steps require O(P) Java objects and transient wire bytes.
            // No region geometry or provider state is copied into the guide.
            var path = new ArrayList<PathStep>((int) count);
            for (long i = 0; i < count; i++) {
                var step = RgnSessionPathStep.asSlice(output, i);
                path.add(new PathStep(RgnSessionPathStep.state(step), RgnSessionPathStep.hasAction(step) == 0
                    ? OptionalLong.empty() : OptionalLong.of(RgnSessionPathStep.action(step))));
            }
            return new PathCopy(status, report, List.copyOf(path));
        } finally {
            busy = false;
        }
    }

    public Resolution resolve(long index, Revision window, long maximumLookupBytes) {
        if (index < 0 || maximumLookupBytes < 0) {
            throw new IllegalArgumentException("Negative regional step index or lookup limit");
        }
        enter();
        try (var call = Arena.ofConfined()) {
            var revision = RgnRevision.allocate(call);
            GroundWire.write(revision, window);
            var output = RgnRegionalRouteStep.allocate(call);
            var status = Status.fromWire(RgnNative.rgnRegionalRouteResolve(handle, index, revision,
                maximumLookupBytes, output, reportBuffer));
            update();
            return new Resolution(status, report, status == Status.READY
                ? Optional.of(RegionalRouteWire.step(output)) : Optional.empty());
        } finally {
            busy = false;
        }
    }

    /** Prepare a physical plan for one guide step, with a separately granted work budget. */
    public RegionalRefinement.Result refine(long index, RegionalRefinement input,
                                           RegionalRefinement.Provider provider, Validator world) {
        return refine(index, input, provider, Objects.requireNonNull(world), null, null);
    }

    /** Windows prepared in the same world may transfer under a single execution authority. */
    public RegionalRefinement.Result refineInWorld(long index, RegionalRefinement input,
                                                  RegionalRefinement.Provider provider, RegionalWorld world) {
        return refine(index, input, provider, null, Objects.requireNonNull(world), null);
    }

    /** Refine the first step of a new guide from the previous confirmed stop. */
    public RegionalRefinement.Result refineFromStop(RegionalRefinement input, RegionalRefinement.Provider provider,
                                                    RegionalWorld world, Departure departure) {
        return refine(0, input, provider, null, Objects.requireNonNull(world), Objects.requireNonNull(departure));
    }

    private RegionalRefinement.Result refine(long index, RegionalRefinement input,
                                            RegionalRefinement.Provider provider, Validator validator,
                                            RegionalWorld world, Departure departure) {
        Objects.requireNonNull(provider);
        var worldHandle = world == null ? MemorySegment.NULL : world.handle();
        var validationCallbacks = world == null ? new HostCallbacks() : world.callbacks();
        return refinePlan(index, input, validationCallbacks, (call, lifetime, validation, nativeInput, plan, result) -> {
            try (var transfer = new RegionalRefinementWire(provider, validation)) {
                var load = transfer.stub(call);
                if (departure != null) {
                    return RgnNative.rgnRegionalRouteRefineFromStop(handle, nativeInput, load, MemorySegment.NULL,
                        worldHandle, RegionalRefinementWire.departure(call, departure), plan, result);
                }
                return world == null
                    ? RgnNative.rgnRegionalRouteRefine(handle, index, nativeInput, load, MemorySegment.NULL,
                        validation.groundHost(call, validator, lifetime), plan, result)
                    : RgnNative.rgnRegionalRouteRefineInWorld(handle, index, nativeInput, load, MemorySegment.NULL,
                        worldHandle, plan, result);
            }
        });
    }

    /** Build local Ground and Volume sources directly from the provider's geometry. */
    public RegionalRefinement.Result refineGeometry(long index, RegionalRefinement input,
                                                   RegionalGeometry.Provider provider, RegionalWorld world) {
        return refineGeometry(index, input, provider, world, null);
    }

    /** Refine the first native Ground or Volume step from the previous confirmed stop. */
    public RegionalRefinement.Result refineGeometryFromStop(RegionalRefinement input, RegionalGeometry.Provider provider,
                                                            RegionalWorld world, Departure departure) {
        return refineGeometry(0, input, provider, world, Objects.requireNonNull(departure));
    }

    private RegionalRefinement.Result refineGeometry(long index, RegionalRefinement input,
                                                    RegionalGeometry.Provider provider, RegionalWorld world,
                                                    Departure departure) {
        Objects.requireNonNull(provider);
        var worldHandle = world.handle();
        return refinePlan(index, input, world.callbacks(), (call, lifetime, validation, nativeInput, plan, result) -> {
            try (var transfer = new RegionalGeometryWire(provider, validation)) {
                var load = transfer.stub(call);
                if (departure != null) {
                    return RgnNative.rgnRegionalRouteRefineGeometryFromStop(handle, nativeInput, load, MemorySegment.NULL,
                        worldHandle, RegionalRefinementWire.departure(call, departure), plan, result);
                }
                return RgnNative.rgnRegionalRouteRefineGeometry(handle, index, nativeInput, load,
                    MemorySegment.NULL, worldHandle, plan, result);
            }
        });
    }

    @FunctionalInterface
    private interface OpenRefinement {
        int open(Arena call, Arena lifetime, HostCallbacks validation, MemorySegment input,
                 MemorySegment plan, MemorySegment report);
    }

    private RegionalRefinement.Result refinePlan(long index, RegionalRefinement input,
                                                 HostCallbacks validationCallbacks, OpenRefinement open) {
        if (index < 0) {
            throw new IllegalArgumentException("Negative regional step index");
        }
        enter();
        try (var output = Arena.ofConfined()) {
            var result = RgnRegionalPlanReport.allocate(output);
            var plan = GroundPlanner.openNative(false, validationCallbacks, (call, lifetime, validation, planHandle, planReport) -> {
                int status = open.open(call, lifetime, validation, RegionalRefinementWire.input(call, input),
                    planHandle, result);
                var routeReport = RgnRegionalPlanReport.route(result);
                if (RgnRevision.identity(RgnRegionalRouteReport.topology(routeReport)) != 0) {
                    report = RegionalRouteWire.report(routeReport);
                }
                planReport.copyFrom(RgnRegionalPlanReport.plan(result));
                callbacks.forwardFailure(validation);
                return status;
            });
            return new RegionalRefinement.Result(plan, RgnRegionalPlanReport.finalStep(result) != 0,
                RgnRegionalPlanReport.detailResidentBytes(result), RgnRegionalPlanReport.detailPeakBytes(result));
        } finally {
            busy = false;
        }
    }

    public Status publishRevision(Revision topology) {
        requireOpen();
        try (var call = Arena.ofConfined()) {
            var value = RgnRevision.allocate(call);
            GroundWire.write(value, topology);
            var status = Status.fromWire(RgnNative.rgnRegionalRoutePublishRevision(handle, value));
            if (status == Status.READY) {
                advance(0);
            }
            return status;
        }
    }

    private Report update() {
        report = RegionalRouteWire.report(reportBuffer);
        callbacks.checkFailure();
        return report;
    }

    private void enter() {
        requireOpen();
        callbacks.reset();
        busy = true;
    }

    private void requireOpen() {
        if (Thread.currentThread() != owner) {
            throw new WrongThreadException("RGN regional route belongs to another thread");
        }
        if (!lifetime.scope().isAlive() || busy) {
            throw new IllegalStateException("RGN regional route is closed or inside a callback");
        }
    }

    @Override
    public void close() {
        if (Thread.currentThread() == owner && !lifetime.scope().isAlive()) {
            return;
        }
        requireOpen();
        var status = Status.fromWire(RgnNative.rgnRegionalRouteDestroy(handle));
        if (status != Status.READY) {
            throw new IllegalStateException("Cannot close regional route: " + status);
        }
        lifetime.close();
    }
}
