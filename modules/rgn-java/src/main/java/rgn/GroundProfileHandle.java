// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import rgn.GroundHost.AnchorValidator;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Report;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Limits;
import rgn.GroundRequest.Mesh;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Settings;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.internal.ffm.RgnNamedGroundMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Immutable resolved native Ground profile. Use and close it on its creating thread. */
public final class GroundProfileHandle implements AutoCloseable {
    public record NamedMove(String key, Move movement) {
        public NamedMove {
            Objects.requireNonNull(key);
            Objects.requireNonNull(movement);
        }
    }

    /** Setup caps for work, wire/conversion bytes, and each native table. */
    public record SetupLimits(long work, long inputBytes, long keyBytes, long catalogueBytes, long selectionBytes) {
        public SetupLimits {
            if (work < 0 || inputBytes < 0 || keyBytes < 0 || catalogueBytes < 0 || selectionBytes < 0) {
                throw new IllegalArgumentException("Profile setup limits must be nonnegative");
            }
        }
    }

    public record AttemptLimits(long work, long inputBytes, long meshTemporaryBytes, long meshRetainedBytes,
                                long meshCells) {
        public AttemptLimits {
            if (work < 0 || inputBytes < 0 || meshTemporaryBytes < 0 || meshRetainedBytes < 0 || meshCells < 0) {
                throw new IllegalArgumentException("Ground attempt limits must be nonnegative");
            }
        }

        static AttemptLimits from(Limits limits) {
            return new AttemptLimits(limits.work(), limits.inputBytes(), limits.meshTemporaryBytes(),
                limits.meshRetainedBytes(), limits.meshCells());
        }
    }

    public record Attempt(Revision world, Revision request, long body, Mesh mesh, Vec3 gravity,
                          State initial, State terminal) {}

    private final Thread owner = Thread.currentThread();
    private final long setupWork;
    private final AttemptLimits defaults;
    private MemorySegment handle;

    private GroundProfileHandle(MemorySegment handle, long setupWork, AttemptLimits defaults) {
        this.handle = handle;
        this.setupWork = setupWork;
        this.defaults = defaults;
    }

    static GroundProfileHandle resolve(Revision profile, Revision catalogueRevision, List<NamedMove> catalogue,
                                       List<String> selection, Settings settings, Limits limits,
                                       SetupLimits setup, NavigationOptions options) {
        if (catalogue.size() > limits.movementChoices() || selection.size() > limits.movementChoices()) {
            throw GroundPlanner.inputLimit();
        }
        var defaults = AttemptLimits.from(limits);
        try (var call = Arena.ofConfined()) {
            var wire = new SteeringWire(call, setup.inputBytes(), Long.MAX_VALUE);
            int entryCount = catalogue.size();
            int selectedCount = selection.size();
            var entries = RgnNamedGroundMove.allocateArray(entryCount, wire);
            var keys = RgnSteeringKey.allocateArray(selectedCount, wire);
            int index = 0;
            for (var entry : catalogue) {
                var target = RgnNamedGroundMove.asSlice(entries, index++);
                writeKey(wire, RgnNamedGroundMove.key(target), entry.key(), setup.inputBytes());
                GroundWire.write(RgnNamedGroundMove.movement(target), entry.movement());
            }
            GroundWire.requireSize(index, entryCount);
            index = 0;
            for (var key : selection) {
                writeKey(wire, RgnSteeringKey.asSlice(keys, index++), key, setup.inputBytes());
            }
            GroundWire.requireSize(index, selectedCount);
            var input = GroundProfileWire.settings(call, profile, catalogueRevision, settings, limits, setup);
            var result = call.allocate(ADDRESS);
            var work = call.allocate(JAVA_LONG);
            var status = Status.fromWire(RgnNative.rgnGroundProfileCreate(input, entries, entryCount, keys,
                selectedCount, NavigationOptions.write(call, options), result, work));
            if (status != Status.READY) {
                throw failure(status, work.get(JAVA_LONG, 0));
            }
            var handle = result.get(ADDRESS, 0);
            if (handle.equals(MemorySegment.NULL)) {
                throw new LinkageError("RGN returned no Ground profile handle");
            }
            try {
                return new GroundProfileHandle(handle, work.get(JAVA_LONG, 0), defaults);
            } catch (Throwable error) {
                RgnNative.rgnGroundProfileDestroy(handle);
                throw error;
            }
        } catch (SteeringWire.Failure error) {
            throw failure(error.status, 0);
        }
    }

    private static void writeKey(SteeringWire wire, MemorySegment output, String key, long inputBytes) {
        // Every valid UTF-16 sequence needs at least this many UTF-8 bytes.
        // Bound the length scan before handing the key to the shared encoder.
        if (key.length() > inputBytes - wire.used()) {
            throw GroundPlanner.inputLimit();
        }
        wire.writeKey(output, key, true);
    }

    /** Native setup work is separate from each plan's work counter. */
    public long setupWork() {
        return setupWork;
    }

    public Plan open(Attempt attempt, GroundHost host, AnchorValidator anchors) {
        return open(attempt, host, anchors, defaults);
    }

    public Plan open(Attempt attempt, GroundHost host, AnchorValidator anchors, AttemptLimits limits) {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            throw new IllegalStateException("RGN Ground profile is closed");
        }
        Objects.requireNonNull(host);
        var triangles = attempt.mesh().triangles();
        var geometry = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
        if (geometry.wireBytes() > limits.inputBytes()) {
            throw GroundPlanner.inputLimit();
        }
        return GroundPlanner.openNative(false, (call, lifetime, callbacks, result, report) ->
            RgnNative.rgnGroundProfileOpen(handle, GroundProfileWire.request(call, attempt, limits),
                geometry.triangles(call), geometry.triangleCount(), callbacks.groundHost(call, host, lifetime),
                anchors == null ? MemorySegment.NULL : callbacks.anchor(anchors, call), result, report));
    }

    @Override
    public void close() {
        requireOwner();
        if (!handle.equals(MemorySegment.NULL)) {
            var status = Status.fromWire(RgnNative.rgnGroundProfileDestroy(handle));
            if (status != Status.READY) {
                throw failure(status, 0);
            }
            handle = MemorySegment.NULL;
        }
    }

    private void requireOwner() {
        if (Thread.currentThread() != owner) {
            throw failure(Status.WRONG_THREAD, 0);
        }
    }

    private static PlanningException failure(Status status, long work) {
        return new PlanningException(new Report(status, work, 0, 0, 0), null);
    }
}
