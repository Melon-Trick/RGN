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
import rgn.RegionalRefinement.Departure;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRegionalPlanReport;
import rgn.internal.ffm.RgnRegionalRepairInput;
import rgn.internal.ffm.RgnRegionalRouteReport;
import rgn.internal.ffm.RgnRegionalRouteStep;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSessionPathStep;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.navigation.PlanAccess;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.movement.CubicMovement;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Owner-thread search and lookup of an abstract, revisable regional itinerary. */
public final class RegionalRoute implements AutoCloseable {
    public record
        Limits(long work, long maximumStates, long maximumQueuedEntries, long maximumSearchBytes,
            long maximumEdgesPerExpansion, long maximumEdgeBytes, long maximumPathBytes) {
        public Limits {
            if (work < 0 || maximumStates < 0 || maximumQueuedEntries < 0 || maximumSearchBytes < 0
                || maximumEdgesPerExpansion < 0 || maximumEdgeBytes < 0 || maximumPathBytes < 0) {
                throw new IllegalArgumentException("Regional route limits must be nonnegative");
            }
        }
    }

    public record Input(Revision topology, long start, long goal, long body, SearchStrategy strategy,
        boolean complete, Limits limits) {}
    public record Edge(long target, long action, double cost, int priority) {}
    public record Anchor(Revision region, long local) {}
    public record Port(long departure, long arrival, CubicMovement movement) {}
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
    public record RepairSettings(Revision query, Revision configuration,
        RegionalRefinement physical, long maximumExclusions, long maximumExclusionBytes) {
        public RepairSettings {
            if (maximumExclusions < 0 || maximumExclusionBytes < 0) {
                throw new IllegalArgumentException("Regional exclusion limits must be nonnegative");
            }
        }
    }
    public record RepairUpdate(Status status, Report guide) {}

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
    private final RegionalWorld repairWorld;
    private boolean busy;
    private Report report;

    private RegionalRoute(Arena lifetime, MemorySegment handle, RegionalRouteWire callbacks,
        MemorySegment reportBuffer, long maximumPathBytes, Report report,
        RegionalWorld repairWorld) {
        this.lifetime = lifetime;
        this.handle = handle;
        this.callbacks = callbacks;
        this.reportBuffer = reportBuffer;
        this.maximumPathBytes = maximumPathBytes;
        this.report = report;
        this.repairWorld = repairWorld;
    }

    public static RegionalRoute open(Path library, Input input, Host host) throws IOException {
        NativeLibrary.load(library);
        return open(input, host);
    }

    /** Open using the RGN library already loaded by a planner. */
    public static RegionalRoute open(Input input, Host host) {
        return open(input, host, null, null);
    }

    /** Physical attempts and search use the same cumulative grant from input. */
    public static RegionalRoute openRepair(
        Input input, Host host, RepairSettings settings, RegionalWorld world) {
        return open(input, host, Objects.requireNonNull(settings), Objects.requireNonNull(world));
    }

    private static RegionalRoute open(
        Input input, Host host, RepairSettings repair, RegionalWorld world) {
        Objects.requireNonNull(host);
        var lifetime = Arena.ofConfined();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var callbacks = new RegionalRouteWire(host);
            var output = call.allocate(ADDRESS);
            var reportBuffer = RgnRegionalRouteReport.allocate(lifetime);
            var nativeInput = RegionalRouteWire.input(call, input);
            var hostWire = callbacks.host(call, lifetime);
            var status = NativeStatus.decode(repair == null
                    ? RgnNative.rgnRegionalRouteOpen(nativeInput, hostWire, output, reportBuffer)
                    : RgnNative.rgnRegionalRepairOpen(nativeInput, hostWire,
                          repairInput(call, repair), world.handle(), output, reportBuffer));
            handle = output.get(ADDRESS, 0);
            callbacks.checkFailure();
            if (status != Status.READY && status != Status.PLANNING
                && !(repair != null && status == Status.NO_PATH
                    && !handle.equals(MemorySegment.NULL))) {
                throw new NavigationPlan.PlanningException(
                    new NavigationPlan.Report(
                        status, RgnRegionalRouteReport.work(reportBuffer), 0, 0, 0),
                    null);
            }
            var route = new RegionalRoute(lifetime, handle, callbacks, reportBuffer,
                input.limits().maximumPathBytes(), RegionalRouteWire.report(reportBuffer), world);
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

    private static MemorySegment repairInput(Arena call, RepairSettings settings) {
        var wire = RgnRegionalRepairInput.allocate(call);
        GeometryWire.write(RgnRegionalRepairInput.query(wire), settings.query());
        GeometryWire.write(RgnRegionalRepairInput.configuration(wire), settings.configuration());
        RgnRegionalRepairInput.physical(wire).copyFrom(
            RegionalRefinementWire.input(call, settings.physical()));
        RgnRegionalRepairInput.maximumExclusions(wire, settings.maximumExclusions());
        RgnRegionalRepairInput.maximumExclusionBytes(wire, settings.maximumExclusionBytes());
        return wire;
    }

    /** Restart explicitly under the current view, adopting any published topology revision. */
    public RepairUpdate restartRepair(long start) {
        requireRepair();
        enter();
        try {
            var status = NativeStatus.decode(
                RgnNative.rgnRegionalRepairRestart(handle, start, reportBuffer));
            return new RepairUpdate(status, update());
        } finally {
            busy = false;
        }
    }

    /** Submit a failed plan as evidence. Only complete native search exhaustion can exclude an arc. */
    public RepairUpdate exclude(NavigationPlan failed) {
        requireRepair();
        try (var failedAccess = PlanAccess.read(failed)) {
            enter();
            try {
                var status = NativeStatus.decode(RgnNative.rgnRegionalRepairExclude(
                    handle, failedAccess.handle(), reportBuffer));
                return new RepairUpdate(status, update());
            } finally {
                busy = false;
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
            var status = NativeStatus.decode(
                RgnNative.rgnRegionalRouteAdvance(handle, expansions, reportBuffer));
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
            if (count < 0 || count > Integer.MAX_VALUE
                || count > maximumPathBytes / RgnSessionPathStep.sizeof()) {
                return new PathCopy(Status.MEMORY_LIMIT, report, List.of());
            }
            var output =
                count == 0 ? MemorySegment.NULL : RgnSessionPathStep.allocateArray(count, call);
            var status = NativeStatus.decode(
                RgnNative.rgnRegionalRouteCopy(handle, output, count, reportBuffer));
            update();
            if (status != Status.READY) {
                return new PathCopy(status, report, List.of());
            }
            // P steps require O(P) Java objects and transient wire bytes.
            // No region geometry or provider state is copied into the guide.
            var path = new ArrayList<PathStep>((int) count);
            for (long i = 0; i < count; i++) {
                var step = RgnSessionPathStep.asSlice(output, i);
                path.add(new PathStep(RgnSessionPathStep.state(step),
                    RgnSessionPathStep.hasAction(step) == 0
                        ? OptionalLong.empty()
                        : OptionalLong.of(RgnSessionPathStep.action(step))));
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
            GeometryWire.write(revision, window);
            var output = RgnRegionalRouteStep.allocate(call);
            var status = NativeStatus.decode(RgnNative.rgnRegionalRouteResolve(
                handle, index, revision, maximumLookupBytes, output, reportBuffer));
            update();
            return new Resolution(status, report,
                status == Status.READY ? Optional.of(RegionalRouteWire.step(output))
                                       : Optional.empty());
        } finally {
            busy = false;
        }
    }

    /** Prepare a physical plan for one guide step, with a separately granted work budget. */
    public RegionalRefinement.Result refine(long index, RegionalRefinement input,
        RegionalRefinement.Provider provider, MovementValidator world) {
        return refine(index, input, provider, Objects.requireNonNull(world), null, null);
    }

    /** Windows prepared in the same world may transfer under a single execution authority. */
    public RegionalRefinement.Result refineInWorld(long index, RegionalRefinement input,
        RegionalRefinement.Provider provider, RegionalWorld world) {
        return refine(index, input, provider, null, Objects.requireNonNull(world), null);
    }

    /** Refine the first step of a new guide from the previous confirmed stop. */
    public RegionalRefinement.Result refineFromStop(RegionalRefinement input,
        RegionalRefinement.Provider provider, RegionalWorld world, Departure departure) {
        return refine(0, input, provider, null, Objects.requireNonNull(world),
            Objects.requireNonNull(departure));
    }

    private RegionalRefinement.Result refine(long index, RegionalRefinement input,
        RegionalRefinement.Provider provider, MovementValidator validator, RegionalWorld world,
        Departure departure) {
        Objects.requireNonNull(provider);
        var worldHandle = world == null ? MemorySegment.NULL : world.handle();
        var validationCallbacks = world == null ? new HostCallbacks() : world.callbacks();
        return refinePlan(
            index, validationCallbacks, false, (call, lifetime, validation, plan, result) -> {
                try (var transfer = new RegionalRefinementWire(provider, validation)) {
                    var nativeInput = RegionalRefinementWire.input(call, input);
                    var load = transfer.stub(call);
                    if (departure != null) {
                        return RgnNative.rgnRegionalRouteRefineFromStop(handle, nativeInput, load,
                            MemorySegment.NULL, worldHandle,
                            RegionalRefinementWire.departure(call, departure), plan, result);
                    }
                    return world == null
                        ? RgnNative.rgnRegionalRouteRefine(handle, index, nativeInput, load,
                              MemorySegment.NULL, validation.preparationHost(call, validator, lifetime),
                              plan, result)
                        : RgnNative.rgnRegionalRouteRefineInWorld(handle, index, nativeInput, load,
                              MemorySegment.NULL, worldHandle, plan, result);
                }
            });
    }

    /** Build local Ground and Volume sources directly from the provider's geometry. */
    public RegionalRefinement.Result refineGeometry(long index, RegionalRefinement input,
        RegionalGeometry.Provider provider, RegionalWorld world) {
        return refineGeometry(index, input, provider, world, null);
    }

    /** Refine the first native Ground or Volume step from the previous confirmed stop. */
    public RegionalRefinement.Result refineGeometryFromStop(RegionalRefinement input,
        RegionalGeometry.Provider provider, RegionalWorld world, Departure departure) {
        return refineGeometry(0, input, provider, world, Objects.requireNonNull(departure));
    }

    private RegionalRefinement.Result refineGeometry(long index, RegionalRefinement input,
        RegionalGeometry.Provider provider, RegionalWorld world, Departure departure) {
        Objects.requireNonNull(provider);
        var worldHandle = world.handle();
        return refinePlan(
            index, world.callbacks(), false, (call, lifetime, validation, plan, result) -> {
                try (var transfer = new RegionalGeometryWire(provider, validation)) {
                    var nativeInput = RegionalRefinementWire.input(call, input);
                    var load = transfer.stub(call);
                    if (departure != null) {
                        return RgnNative.rgnRegionalRouteRefineGeometryFromStop(handle, nativeInput,
                            load, MemorySegment.NULL, worldHandle,
                            RegionalRefinementWire.departure(call, departure), plan, result);
                    }
                    return RgnNative.rgnRegionalRouteRefineGeometry(handle, index, nativeInput,
                        load, MemorySegment.NULL, worldHandle, plan, result);
                }
            });
    }

    /** Prepare a declared step and retain native failure evidence in its plan handle. */
    public RegionalRefinement.Result refineRepair(
        long index, Revision window, RegionalRefinement.Provider provider) {
        Objects.requireNonNull(provider);
        requireRepair();
        return refinePlan(
            index, repairWorld.callbacks(), true, (call, lifetime, validation, plan, result) -> {
                try (var transfer = new RegionalRefinementWire(provider, validation)) {
                    return RgnNative.rgnRegionalRepairRefine(handle, index,
                        wireRevision(call, window), transfer.stub(call), MemorySegment.NULL,
                        MemorySegment.NULL, plan, result);
                }
            });
    }

    /** Prepare a native Ground or Volume step under the repair view's fixed settings. */
    public RegionalRefinement.Result refineRepairGeometry(
        long index, Revision window, RegionalGeometry.Provider provider) {
        Objects.requireNonNull(provider);
        requireRepair();
        return refinePlan(
            index, repairWorld.callbacks(), true, (call, lifetime, validation, plan, result) -> {
                try (var transfer = new RegionalGeometryWire(provider, validation)) {
                    return RgnNative.rgnRegionalRepairRefine(handle, index,
                        wireRevision(call, window), MemorySegment.NULL, transfer.stub(call),
                        MemorySegment.NULL, plan, result);
                }
            });
    }

    private static MemorySegment wireRevision(Arena call, Revision revision) {
        var value = RgnRevision.allocate(call);
        GeometryWire.write(value, revision);
        return value;
    }

    private void requireRepair() {
        requireOpen();
        if (repairWorld == null) {
            throw new IllegalStateException("RGN route has no repair view");
        }
    }

    @FunctionalInterface
    private interface OpenRefinement {
        int open(Arena call, Arena lifetime, HostCallbacks validation, MemorySegment plan,
            MemorySegment report);
    }

    private RegionalRefinement.Result refinePlan(
        long index, HostCallbacks validationCallbacks, boolean retainNoPath, OpenRefinement open) {
        if (index < 0) {
            throw new IllegalArgumentException("Negative regional step index");
        }
        enter();
        try (var output = Arena.ofConfined()) {
            var result = RgnRegionalPlanReport.allocate(output);
            var plan = NativePlan.open(retainNoPath, validationCallbacks,
                (call, lifetime, validation, planHandle, planReport) -> {
                    int status = open.open(call, lifetime, validation, planHandle, result);
                    var routeReport = RgnRegionalPlanReport.route(result);
                    if (RgnRevision.identity(RgnRegionalRouteReport.topology(routeReport)) != 0) {
                        report = RegionalRouteWire.report(routeReport);
                    }
                    planReport.copyFrom(RgnRegionalPlanReport.plan(result));
                    callbacks.forwardFailure(validation);
                    return status;
                });
            return new RegionalRefinement.Result(plan, RgnRegionalPlanReport.finalStep(result) != 0,
                RgnRegionalPlanReport.detailResidentBytes(result),
                RgnRegionalPlanReport.detailPeakBytes(result));
        } finally {
            busy = false;
        }
    }

    public Status publishRevision(Revision topology) {
        requireOpen();
        try (var call = Arena.ofConfined()) {
            var value = RgnRevision.allocate(call);
            GeometryWire.write(value, topology);
            var status =
                NativeStatus.decode(RgnNative.rgnRegionalRoutePublishRevision(handle, value));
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
        var status = NativeStatus.decode(RgnNative.rgnRegionalRouteDestroy(handle));
        if (status != Status.READY) {
            throw new IllegalStateException("Cannot close regional route: " + status);
        }
        lifetime.close();
    }
}
