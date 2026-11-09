// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.regional;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnRegionalAnchor;
import rgn.internal.ffm.RgnRegionalEvaluate;
import rgn.internal.ffm.RgnRegionalExpand;
import rgn.internal.ffm.RgnRegionalLookupAnchor;
import rgn.internal.ffm.RgnRegionalLookupPort;
import rgn.internal.ffm.RgnRegionalPort;
import rgn.internal.ffm.RgnRegionalRouteEdge;
import rgn.internal.ffm.RgnRegionalRouteHost;
import rgn.internal.ffm.RgnRegionalRouteInput;
import rgn.internal.ffm.RgnRegionalRouteReport;
import rgn.internal.ffm.RgnRegionalRouteStep;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.regional.RegionalRoute.Anchor;
import rgn.navigation.regional.RegionalRoute.Host;
import rgn.navigation.regional.RegionalRoute.Input;
import rgn.navigation.regional.RegionalRoute.PortInfo;
import rgn.navigation.regional.RegionalRoute.Report;
import rgn.navigation.regional.RegionalRoute.Step;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

public final class RegionalRouteWire {
    private final Host host;
    private Throwable failure;

    public RegionalRouteWire(Host host) {
        this.host = host;
    }

    public void reset() {
        failure = null;
    }

    public void checkFailure() {
        if (failure != null) {
            throw new IllegalStateException("RGN regional topology callback failed", failure);
        }
    }

    public void forwardFailure(HostCallbacks callbacks) {
        if (failure != null) {
            callbacks.failed(failure);
        }
    }

    private int failed(Throwable error) {
        failure = error;
        return NativeStatus.encode(Status.CALLBACK_FAILURE);
    }

    public MemorySegment host(Arena call, Arena lifetime) {
        var wire = RgnRegionalRouteHost.allocate(call);
        RgnRegionalRouteHost.evaluate(wire, RgnRegionalEvaluate.allocate(this::evaluate, lifetime));
        RgnRegionalRouteHost.expand(wire, RgnRegionalExpand.allocate(this::expand, lifetime));
        RgnRegionalRouteHost.anchor(wire, RgnRegionalLookupAnchor.allocate(this::anchor, lifetime));
        RgnRegionalRouteHost.port(wire, RgnRegionalLookupPort.allocate(this::port, lifetime));
        return wire;
    }

    private int evaluate(
        MemorySegment user, long state, MemorySegment output, long available, MemorySegment work) {
        try {
            var value = host.evaluate(state, available);
            int status = CallbackStatus.outcome(value.status(), value.work(), available, work);
            if (status == NativeStatus.encode(Status.READY)) {
                output.reinterpret(JAVA_DOUBLE.byteSize()).set(JAVA_DOUBLE, 0, value.heuristic());
            }
            return status;
        } catch (Throwable error) {
            return failed(error);
        }
    }

    private int expand(MemorySegment user, long state, MemorySegment output, long capacity,
        MemorySegment count, long available, MemorySegment work) {
        try {
            var value = host.expand(state, capacity, available);
            int status = CallbackStatus.outcome(value.status(), value.work(), available, work);
            if (status != NativeStatus.encode(Status.READY)) {
                return status;
            }
            int size = value.edges().size();
            if (size > capacity) {
                return NativeStatus.encode(Status.MEMORY_LIMIT);
            }
            // Serialize only N emitted records into the caller's E-slot
            // buffer. No secondary wire allocation is needed for expansion.
            var edges = size == 0 ? MemorySegment.NULL
                                  : output.reinterpret(size * RgnRegionalRouteEdge.sizeof());
            int index = 0;
            for (var edge : value.edges()) {
                var entry = RgnRegionalRouteEdge.asSlice(edges, index++);
                RgnRegionalRouteEdge.target(entry, edge.target());
                RgnRegionalRouteEdge.action(entry, edge.action());
                RgnRegionalRouteEdge.cost(entry, edge.cost());
                RgnRegionalRouteEdge.priority(entry, edge.priority());
            }
            if (index != size) {
                throw new IllegalArgumentException("Edge list changed during regional expansion");
            }
            count.reinterpret(JAVA_LONG.byteSize()).set(JAVA_LONG, 0, size);
            return status;
        } catch (Throwable error) {
            return failed(error);
        }
    }

    private int anchor(
        MemorySegment user, long state, MemorySegment output, long available, MemorySegment work) {
        try {
            var value = host.anchor(state, available);
            int status = CallbackStatus.outcome(value.status(), value.work(), available, work);
            if (status == NativeStatus.encode(Status.READY)) {
                var wire = output.reinterpret(RgnRegionalAnchor.sizeof());
                GeometryWire.write(RgnRegionalAnchor.region(wire), value.anchor().region());
                RgnRegionalAnchor.local(wire, value.anchor().local());
            }
            return status;
        } catch (Throwable error) {
            return failed(error);
        }
    }

    private int port(MemorySegment user, long from, long target, long action, MemorySegment output,
        long available, MemorySegment work) {
        try {
            var value = host.port(from, target, action, available);
            int status = CallbackStatus.outcome(value.status(), value.work(), available, work);
            if (status == NativeStatus.encode(Status.READY)) {
                var wire = output.reinterpret(RgnRegionalPort.sizeof());
                RgnRegionalPort.present(wire, value.port().isPresent() ? 1 : 0);
                value.port().ifPresent(port -> {
                    RgnRegionalPort.departure(wire, port.departure());
                    RgnRegionalPort.arrival(wire, port.arrival());
                    MovementWire.write(RgnRegionalPort.move(wire), port.movement());
                });
            }
            return status;
        } catch (Throwable error) {
            return failed(error);
        }
    }

    public static MemorySegment input(Arena call, Input input) {
        var wire = RgnRegionalRouteInput.allocate(call);
        GeometryWire.write(RgnRegionalRouteInput.topology(wire), input.topology());
        RgnRegionalRouteInput.start(wire, input.start());
        RgnRegionalRouteInput.goal(wire, input.goal());
        RgnRegionalRouteInput.body(wire, input.body());
        RgnRegionalRouteInput.strategy(wire, SearchWire.strategy(input.strategy()));
        RgnRegionalRouteInput.complete(wire, input.complete() ? 1 : 0);
        var limits = input.limits();
        RgnRegionalRouteInput.work(wire, limits.work());
        RgnRegionalRouteInput.maximumStates(wire, limits.maximumStates());
        RgnRegionalRouteInput.maximumQueuedEntries(wire, limits.maximumQueuedEntries());
        RgnRegionalRouteInput.maximumSearchBytes(wire, limits.maximumSearchBytes());
        RgnRegionalRouteInput.maximumEdgesPerExpansion(wire, limits.maximumEdgesPerExpansion());
        RgnRegionalRouteInput.maximumEdgeBytes(wire, limits.maximumEdgeBytes());
        RgnRegionalRouteInput.maximumPathBytes(wire, limits.maximumPathBytes());
        return wire;
    }

    public static Report report(MemorySegment value) {
        return new Report(NativeStatus.decode(RgnRegionalRouteReport.status(value)),
            GeometryWire.revision(RgnRegionalRouteReport.topology(value)),
            RgnRegionalRouteReport.pathSteps(value), RgnRegionalRouteReport.work(value),
            RgnRegionalRouteReport.sourceCalls(value), RgnRegionalRouteReport.expansions(value),
            RgnRegionalRouteReport.peakSearchBytes(value), RgnRegionalRouteReport.cost(value));
    }

    public static Step step(MemorySegment value) {
        var port = RgnRegionalRouteStep.hasPort(value) == 0
            ? Optional.<PortInfo>empty()
            : Optional.of(new PortInfo(RgnRegionalRouteStep.departure(value),
                  RgnRegionalRouteStep.arrival(value),
                  GeometryWire.revision(RgnRegionalRouteStep.model(value)),
                  RgnRegionalRouteStep.duration(value)));
        return new Step(anchor(RgnRegionalRouteStep.initial(value)),
            anchor(RgnRegionalRouteStep.terminal(value)),
            GeometryWire.revision(RgnRegionalRouteStep.window(value)), port);
    }

    private static Anchor anchor(MemorySegment value) {
        return new Anchor(
            GeometryWire.revision(RgnRegionalAnchor.region(value)), RgnRegionalAnchor.local(value));
    }
}
