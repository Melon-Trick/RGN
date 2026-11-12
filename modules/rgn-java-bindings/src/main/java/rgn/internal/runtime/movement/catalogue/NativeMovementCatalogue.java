// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.movement.catalogue;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.ffm.RgnMovementCatalogueEntry;
import rgn.internal.ffm.RgnMovementCatalogueReport;
import rgn.internal.ffm.RgnMovementCatalogueInput;
import rgn.internal.ffm.RgnMovementCatalogueRow;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.transport.BindingFailures;
import rgn.internal.runtime.movement.NativeMovementModel;
import rgn.movement.HostMovementModel;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.movement.MovementCatalogueWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.MovementRequest.Issue;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Sole Java handle owner, with no catalogue/resolver duplicated in Java. */
public final class NativeMovementCatalogue implements MovementCatalogue {
    private final Thread owner = Thread.currentThread();
    private MemorySegment handle;
    private boolean busy;
    private List<HostMovementModel> modelRoots;
    private NativeMovementCatalogue(MemorySegment handle, List<HostMovementModel> modelRoots) {
        this.handle = handle;
        this.modelRoots = modelRoots;
    }
    public static Build create(MovementCatalogue base, Revision revision, List<Entry> additions,
                               List<Entry> replacements, Limits limits) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(limits);
        try (var access = base == null ? null : borrow(base); var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, limits.maximumWireBytes(), limits.maximumKeyBytes());
            try {
                long count = (long)additions.size() + replacements.size();
                // N reference slots cannot be useful if their fixed wire rows
                // cannot fit. O(1) lower-bound check before O(N) Java capture;
                // variable key/description/duration and alignment costs follow.
                long minimumBytes = RgnMovementCatalogueInput.sizeof() +
                                    RgnMovementCatalogueReport.sizeof() + ADDRESS.byteSize() +
                                    count * RgnMovementCatalogueRow.sizeof();
                if (minimumBytes > limits.maximumWireBytes())
                    throw BindingFailures.inputLimit();
                var added = capture(additions, limits.maximumEntries());
                var replaced = capture(replacements, limits.maximumEntries() - added.size());
                var input = MovementCatalogueWire.input(
                    wire, access == null ? MemorySegment.NULL : access.handle(), revision, added,
                    replaced, limits);
                var output = RgnMovementCatalogueReport.allocate(wire);
                var address = wire.allocate(ADDRESS);
                var status = NativeStatus.decode(
                    RgnNative.rgnMovementCatalogueCreate(input, address, output));
                var handle = address.get(ADDRESS, 0);
                boolean retained = false;
                try {
                    var report = status == Status.REENTRANT
                                     ? refused(status, wire.used())
                                     : MovementCatalogueWire.report(status, output, wire.used());
                    if (status != Status.READY)
                        return new Build(report, Optional.empty());
                    if (handle.equals(MemorySegment.NULL))
                        throw new LinkageError("No native movement catalogue");
                    var roots = NativeMovementModel.captureRoots(
                        report.statistics().orElseThrow().entries(),
                        index -> RgnNative.rgnMovementCatalogueBorrowModelCallbacks(handle, index));
                    var result =
                        new Build(report, Optional.of(new NativeMovementCatalogue(handle, roots)));
                    retained = true;
                    return result;
                } finally {
                    if (!retained && !handle.equals(MemorySegment.NULL))
                        check(RgnNative.rgnMovementCatalogueDestroy(handle));
                }
            } catch (SteeringWire.Failure error) {
                return new Build(refused(error.status, wire.used()), Optional.empty());
            } catch (PlanningException error) {
                return new Build(refused(error.report().status(), wire.used()), Optional.empty());
            }
        }
    }
    static <T> List<T> capture(List<T> input, long maximum) {
        int count = input.size();
        if (count > maximum)
            throw BindingFailures.inputLimit();
        // N references: O(N) bounded capture before any native publication.
        // Host getters and VM metadata are excluded; no input.toArray allocation.
        var result = new ArrayList<T>(count);
        for (int index = 0; index < count; ++index)
            result.add(Objects.requireNonNull(input.get(index)));
        if (input.size() != count)
            throw new IllegalStateException("Catalogue input changed during capture");
        return List.copyOf(result);
    }
    private static Report refused(Status status, long wireBytes) {
        return new Report(status, Issue.NONE, Optional.empty(), wireBytes);
    }
    @Override
    public Build derive(Revision revision, List<Entry> additions, List<Entry> replacements,
                        Limits limits) {
        return create(this, revision, additions, replacements, limits);
    }
    private void requireOpen() {
        if (owner != Thread.currentThread())
            throw new CatalogueException(Status.WRONG_THREAD);
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("Movement catalogue is closed");
    }
    private static void check(int code) {
        var status = NativeStatus.decode(code);
        if (status != Status.READY)
            throw new CatalogueException(status);
    }
    @Override
    public MovementCatalogue share(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative wire quota");
        try (var access = borrow(this); var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, maximumWireBytes, 0);
            var address = wire.allocate(ADDRESS);
            check(RgnNative.rgnMovementCatalogueShare(access.handle(), address));
            var result = address.get(ADDRESS, 0);
            if (result.equals(MemorySegment.NULL))
                throw new LinkageError("No shared native movement catalogue");
            try {
                return new NativeMovementCatalogue(result, access.modelRoots());
            } catch (RuntimeException | Error error) {
                check(RgnNative.rgnMovementCatalogueDestroy(result));
                throw error;
            }
        } catch (SteeringWire.Failure error) {
            throw new CatalogueException(error.status);
        }
    }
    @Override
    public Report inspect(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative wire quota");
        try (var access = borrow(this); var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, maximumWireBytes, 0);
            try {
                var output = RgnMovementCatalogueReport.allocate(wire);
                var status = NativeStatus.decode(
                    RgnNative.rgnMovementCatalogueInspect(access.handle(), output));
                return status == Status.READY
                    ? MovementCatalogueWire.report(status, output, wire.used())
                    : refused(status, wire.used());
            } catch (SteeringWire.Failure error) {
                return refused(error.status, wire.used());
            }
        }
    }
    @Override
    public Read entry(long index, InspectionLimits limits) {
        return read(index, null, limits);
    }
    @Override
    public Read find(String key, InspectionLimits limits) {
        return read(0, Objects.requireNonNull(key), limits);
    }
    private Read read(long index, String key, InspectionLimits limits) {
        try (var access = borrow(this); var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
            try {
                var output = RgnMovementCatalogueEntry.allocate(wire);
                int code;
                if (key == null)
                    code = RgnNative.rgnMovementCatalogueEntry(access.handle(), index, output);
                else {
                    var name = RgnSteeringKey.allocate(wire);
                    MovementCatalogueWire.key(wire, name, key, limits.maximumKeyBytes());
                    code = RgnNative.rgnMovementCatalogueFind(access.handle(), name,
                                                              limits.maximumKeyBytes(), output);
                }
                var status = NativeStatus.decode(code);
                var result = status == Status.READY
                                 ? Optional.of(MovementCatalogueWire.entry(wire, output, limits))
                                 : Optional.<EntryInfo>empty();
                return new Read(status, result, wire.used());
            } catch (SteeringWire.Failure error) {
                return new Read(error.status, Optional.empty(), wire.used());
            } catch (PlanningException error) {
                return new Read(error.report().status(), Optional.empty(), wire.used());
            }
        }
    }
    @Override
    public Selection select(List<String> keys, List<Patch> patches, SelectionLimits limits) {
        return NativeMovementSelection.create(this, keys, patches, limits);
    }
    @Override
    public void close() {
        if (owner != Thread.currentThread())
            throw new CatalogueException(Status.WRONG_THREAD);
        if (handle.equals(MemorySegment.NULL))
            return;
        if (busy)
            throw new CatalogueException(Status.REENTRANT);
        check(RgnNative.rgnMovementCatalogueDestroy(handle));
        handle = MemorySegment.NULL;
        modelRoots = List.of();
    }
    public static Borrow borrow(MovementCatalogue value) {
        if (!(Objects.requireNonNull(value) instanceof NativeMovementCatalogue nativeValue))
            throw new IllegalArgumentException("RGN-created catalogue required");
        return new Borrow(nativeValue);
    }
    public static final class Borrow implements AutoCloseable {
        private NativeMovementCatalogue value;
        private Borrow(NativeMovementCatalogue value) {
            value.requireOpen();
            if (value.busy)
                throw new CatalogueException(Status.REENTRANT);
            value.busy = true;
            this.value = value;
        }
        public MemorySegment handle() {
            if (value == null)
                throw new IllegalStateException("Catalogue borrow ended");
            value.requireOpen();
            return value.handle;
        }
        public List<HostMovementModel> modelRoots() {
            handle();
            return value.modelRoots;
        }
        @Override
        public void close() {
            if (value == null)
                return;
            value.requireOpen();
            value.busy = false;
            value = null;
        }
    }
}
