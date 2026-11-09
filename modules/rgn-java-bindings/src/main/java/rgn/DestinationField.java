// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import java.util.function.BiFunction;
import java.util.function.Function;
import rgn.internal.ffm.RgnDestinationFieldReport;
import rgn.internal.ffm.RgnDestinationLookupReport;
import rgn.internal.ffm.RgnDestinationStateReport;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSessionRevisions;
import rgn.internal.ffm.RgnSteeringFieldObservation;
import rgn.internal.ffm.RgnSteeringSampleReport;
import rgn.internal.ffm.RgnSteeringSampleValue;
import rgn.internal.ffm.RgnVolumeHost;
import rgn.internal.ffm.RgnVolumeInput;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.motion.steering.modes.FieldSteering.Observed;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Shared native destination table and physical source, confined to the creating thread.
 * Load the native library with GroundPlanner or VolumePlanner before building a field.
 * Host snapshot data and sampling/profile semantics remain immutable through the last close.
 */
public final class DestinationField implements AutoCloseable {
    public record Revisions(Revision source, Revision graph) {}

    /** Native requested payloads and control sizes; allocator overhead is separate. */
    public record Memory(long residentBytes, long peakBytes, long controlBytes) {}

    /** States counts entries reaching the root, rather than the entire canonical domain. */
    public record
        Report(Revisions revisions, Revision world, long initial, long destination, long work,
               long states, Memory table, Memory source, Memory geometry, long ownerBytes) {}

    /** An absent report means Java refused before entering the native builder. */
    public record Build(Status status, Optional<DestinationField> field, Optional<Report> report,
                        long wireBytes, Optional<Throwable> callbackFailure) {}

    public record ReadLimits(long maximumWireBytes, long scratchBytes, long work) {
        public ReadLimits {
            if (maximumWireBytes < 0 || scratchBytes < 0 || work < 0) {
                throw new IllegalArgumentException("Field read limits must be nonnegative");
            }
        }
    }

    public record Step(long target, long action) {}

    /** READY with no step identifies the destination; NO_PATH identifies missing coverage. */
    public record Lookup(Status status, Optional<Step> step, long work, long wireBytes) {}

    public record StateResult(Status status, Optional<State> state, long work,
                              long scratchPeakBytes, long wireBytes) {}

    // One arena for all aliases, closed after the last native handle. Upcall
    // stubs and their Java targets remain alive together. O(1) bookkeeping per
    // handle; the shared native geometry/source/table and VM stub costs are
    // separate. Native ownership and Java callback lifetime have the same end.
    private static final class Lifetime {
        final Thread thread = Thread.currentThread();
        final Arena arena = Arena.ofConfined();
        final HostCallbacks callbacks = new HostCallbacks();
        int references = 1;
        boolean busy;
    }

    private final Lifetime lifetime;
    private final Report report;
    private MemorySegment handle;

    private DestinationField(MemorySegment handle, Lifetime lifetime, Report report) {
        this.handle = handle;
        this.lifetime = lifetime;
        this.report = report;
    }

    /** Existing Ground geometry/movement/check/search quotas apply; execution settings are unused.
     * maximumWireBytes bounds flat input records and arrays, excluding the fixed VM upcall stubs.
     */
    public static Build ground(GroundRequest request, Revisions revisions, GroundHost host,
                               long maximumWireBytes) {
        Objects.requireNonNull(host);
        requireWireLimit(maximumWireBytes);
        final GroundWire.Geometry data;
        try {
            data = GroundWire.geometry(request);
        } catch (NavigationPlan.PlanningException failure) {
            return rejected(failure.report().status());
        }
        long fixed = RgnGroundInput.sizeof() + RgnGroundHost.sizeof() +
                     RgnSessionRevisions.sizeof() + RgnDestinationFieldReport.sizeof() +
                     ADDRESS.byteSize();
        if (!fits(fixed, data.wireBytes(), maximumWireBytes)) {
            return rejected(Status.MEMORY_LIMIT);
        }
        if ((long)data.triangleCount() + data.moveCount() > request.limits().work()) {
            return rejected(Status.WORK_LIMIT);
        }
        return open(fixed + data.wireBytes(),
                    (call, owner, output, result)
                        -> RgnNative.rgnDestinationFieldGround(
                            GroundWire.input(call, request), writeRevisions(call, revisions),
                            data.triangles(call), data.triangleCount(), data.moves(call),
                            data.moveCount(), GroundHostWire.write(call, host, owner.arena, owner.callbacks),
                            output, result));
    }

    /** The Volume classifier is borrowed during construction; its validator remains owned. */
    public static Build volume(VolumeRequest request, Revisions revisions, VolumeHost host,
                               long maximumWireBytes) {
        Objects.requireNonNull(host);
        requireWireLimit(maximumWireBytes);
        final VolumeWire.Inputs data;
        try {
            data = VolumeWire.inputs(request);
        } catch (NavigationPlan.PlanningException failure) {
            return rejected(failure.report().status());
        }
        long fixed = RgnVolumeInput.sizeof() + RgnVolumeHost.sizeof() +
                     RgnSessionRevisions.sizeof() + RgnDestinationFieldReport.sizeof() +
                     ADDRESS.byteSize();
        if (!fits(fixed, data.wireBytes(), maximumWireBytes)) {
            return rejected(Status.MEMORY_LIMIT);
        }
        if ((long)data.variantCount() + data.moveCount() > request.limits().preparation().work()) {
            return rejected(Status.WORK_LIMIT);
        }
        return open(fixed + data.wireBytes(),
                    (call, owner, output, result)
                        -> RgnNative.rgnDestinationFieldVolume(
                            VolumeWire.input(call, request), writeRevisions(call, revisions),
                            data.variants(call), data.variantCount(), data.moves(call),
                            data.moveCount(),
                            VolumeHostWire.volumeHost(call, owner.arena, owner.callbacks, host),
                            output, result));
    }

    private static void requireWireLimit(long bytes) {
        if (bytes < 0) {
            throw new IllegalArgumentException("Field wire limit must be nonnegative");
        }
    }

    private static boolean fits(long fixed, long arrays, long limit) {
        return fixed <= limit && arrays <= limit - fixed;
    }

    private static Build rejected(Status status) {
        return new Build(status, Optional.empty(), Optional.empty(), 0, Optional.empty());
    }

    @FunctionalInterface
    private interface Open {
        int invoke(Arena call, Lifetime owner, MemorySegment handle, MemorySegment report);
    }

    private static Build open(long wireBytes, Open operation) {
        var lifetime = new Lifetime();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var output = call.allocate(ADDRESS);
            var result = RgnDestinationFieldReport.allocate(call);
            int code;
            lifetime.busy = true;
            try {
                code = operation.invoke(call, lifetime, output, result);
            } finally {
                lifetime.busy = false;
                handle = output.get(ADDRESS, 0);
            }
            var status = NativeStatus.decode(code);
            if ((status == Status.READY) == handle.equals(MemorySegment.NULL)) {
                throw new LinkageError("Inconsistent native field handle and status " + status);
            }
            var report = readReport(result);
            var field = status == Status.READY
                            ? Optional.of(new DestinationField(handle, lifetime, report))
                            : Optional.<DestinationField>empty();
            var build = new Build(status, field, Optional.of(report), wireBytes,
                                  Optional.ofNullable(lifetime.callbacks.takeFailure()));
            transferred = field.isPresent();
            return build;
        } finally {
            if (!transferred) {
                if (!handle.equals(MemorySegment.NULL)) {
                    RgnNative.rgnDestinationFieldDestroy(handle);
                }
                lifetime.arena.close();
            }
        }
    }

    private static MemorySegment writeRevisions(Arena call, Revisions revisions) {
        var output = RgnSessionRevisions.allocate(call);
        GeometryWire.write(RgnSessionRevisions.source(output), revisions.source());
        GeometryWire.write(RgnSessionRevisions.graph(output), revisions.graph());
        return output;
    }

    private static Report readReport(MemorySegment input) {
        return new Report(
            new Revisions(GeometryWire.revision(RgnDestinationFieldReport.source(input)),
                          GeometryWire.revision(RgnDestinationFieldReport.graph(input))),
            GeometryWire.revision(RgnDestinationFieldReport.world(input)),
            RgnDestinationFieldReport.initial(input), RgnDestinationFieldReport.destination(input),
            RgnDestinationFieldReport.work(input), RgnDestinationFieldReport.states(input),
            new Memory(RgnDestinationFieldReport.tableBytes(input),
                       RgnDestinationFieldReport.tablePeakBytes(input),
                       RgnDestinationFieldReport.tableControlBytes(input)),
            new Memory(RgnDestinationFieldReport.sourceBytes(input),
                       RgnDestinationFieldReport.sourcePeakBytes(input),
                       RgnDestinationFieldReport.sourceControlBytes(input)),
            new Memory(RgnDestinationFieldReport.geometryBytes(input),
                       RgnDestinationFieldReport.geometryPeakBytes(input),
                       RgnDestinationFieldReport.geometryControlBytes(input)),
            RgnDestinationFieldReport.ownerBytes(input));
    }

    public Report report() {
        requireOpen();
        return report;
    }

    /** Share the existing table/source and callback lifetime in O(1) work and fixed handle storage. */
    public DestinationField share() {
        enter();
        var shared = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            if (lifetime.references == Integer.MAX_VALUE) {
                throw new IllegalStateException("Field handle count is exhausted");
            }
            var output = call.allocate(ADDRESS);
            var status = NativeStatus.decode(RgnNative.rgnDestinationFieldShare(handle, output));
            shared = output.get(ADDRESS, 0);
            if (status != Status.READY) {
                throw new IllegalStateException("Field share failed: " + status);
            }
            if (shared.equals(MemorySegment.NULL)) {
                throw new LinkageError("RGN returned no shared field handle");
            }
            var result = new DestinationField(shared, lifetime, report);
            ++lifetime.references;
            transferred = true;
            return result;
        } finally {
            if (!transferred && !shared.equals(MemorySegment.NULL)) {
                RgnNative.rgnDestinationFieldDestroy(shared);
            }
            lifetime.busy = false;
        }
    }

    public Lookup lookup(long state, Revision expectedGraph, ReadLimits limits) {
        return read(limits, wire -> {
            var expected = RgnRevision.allocate(wire);
            GeometryWire.write(expected, expectedGraph);
            var output = RgnDestinationLookupReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnDestinationFieldLookup(
                handle, state, expected, limits.work(), output));
            var step = RgnDestinationLookupReport.hasStep(output) == 0
                           ? Optional.<Step>empty()
                           : Optional.of(new Step(RgnDestinationLookupReport.target(output),
                                                  RgnDestinationLookupReport.action(output)));
            return new Lookup(status, step, RgnDestinationLookupReport.work(output), wire.used());
        }, (failure, bytes) -> new Lookup(failure.status, Optional.empty(), 0, bytes));
    }

    /** The host selects a canonical ID under this field's source revision. */
    public StateResult state(long state, ReadLimits limits) {
        return read(limits, wire -> {
            var output = RgnDestinationStateReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnDestinationFieldState(
                handle, state, limits.work(), limits.scratchBytes(), output));
            var value =
                RgnDestinationStateReport.hasState(output) == 0
                    ? Optional.<State>empty()
                    : Optional.of(GeometryWire.state(RgnDestinationStateReport.state(output)));
            return new StateResult(status, value, RgnDestinationStateReport.work(output),
                                   RgnDestinationStateReport.scratchPeakBytes(output), wire.used());
        }, (failure, bytes) -> new StateResult(failure.status, Optional.empty(), 0, 0, bytes));
    }

    /** Produces a velocity preference. Prepare and admit the current body's physical movement separately.
     * Location and current must identify the same observation and a compatible profile.
     * The root's zero velocity leaves arrival detection to the execution authority.
     * A stationary non-root action is refused because it has no translation direction.
     */
    public Outcome<Drive> follow(long state, Observed location, Observed current, double speed,
                                 ReadLimits limits) {
        return read(
            limits,
            wire
            -> {
                var sampled = RgnSteeringFieldObservation.allocate(wire);
                var observed = RgnSteeringFieldObservation.allocate(wire);
                var output = RgnSteeringSampleReport.allocate(wire);
                SteeringWire.writeFieldObservation(sampled, location);
                SteeringWire.writeFieldObservation(observed, current);
                var status = NativeStatus.decode(RgnNative.rgnDestinationFieldFollow(
                    handle, state, sampled, observed, speed, limits.work(), limits.scratchBytes(),
                    output));
                var preference =
                    RgnSteeringSampleReport.hasPreference(output) == 0
                        ? Optional.<Drive>empty()
                        : Optional.of(SteeringWire.readVelocityDrive(
                              RgnSteeringSampleValue.drive(RgnSteeringSampleReport.value(output))));
                return new Outcome<>(status, SteeringWire.issue(RgnSteeringSampleReport.issue(output)),
                                     preference, RgnSteeringSampleReport.work(output), wire.used(),
                                     0);
            },
            (failure,
             bytes) -> new Outcome<>(failure.status, failure.issue, Optional.empty(), 0, bytes, 0));
    }

    private <T> T read(ReadLimits limits, Function<SteeringWire, T> operation,
                       BiFunction<SteeringWire.Failure, Long, T> refused) {
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), 0);
            try {
                // The reader encodes a fixed number of records in O(1) work and
                // temporary wire bytes. Native lookup/source/scratch costs are
                // separate and use this reader's explicit quotas.
                return operation.apply(wire);
            } catch (SteeringWire.Failure failure) {
                return refused.apply(failure, wire.used());
            }
        } finally {
            lifetime.busy = false;
        }
    }

    private void requireOwner() {
        if (Thread.currentThread() != lifetime.thread) {
            throw new WrongThreadException("The destination field belongs to another thread");
        }
    }

    private void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL) || lifetime.busy) {
            throw new IllegalStateException("The destination field is closed or inside a callback");
        }
    }

    private void enter() {
        requireOpen();
        lifetime.callbacks.takeFailure();
        lifetime.busy = true;
    }

    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            return;
        }
        enter();
        try {
            var status = NativeStatus.decode(RgnNative.rgnDestinationFieldDestroy(handle));
            if (status != Status.READY) {
                throw new IllegalStateException("Field close failed: " + status);
            }
            handle = MemorySegment.NULL;
            if (--lifetime.references == 0) {
                lifetime.arena.close();
            }
        } finally {
            lifetime.busy = false;
        }
    }
}
