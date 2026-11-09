// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.profile;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import rgn.internal.ffm.RgnNamedGroundMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.ground.GroundProfileWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.movement.AnchorValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundProfileHandle;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Immutable resolved native Ground profile. Use and close it on its creating thread. */
public final class NativeGroundProfileHandle implements GroundProfileHandle {
    /** Setup caps for work, wire/conversion bytes, and each native table. */

    private final Thread owner = Thread.currentThread();
    private final long setupWork;
    private final AttemptLimits defaults;
    private MemorySegment handle;
    private boolean opening;

    private NativeGroundProfileHandle(
        MemorySegment handle, long setupWork, AttemptLimits defaults) {
        this.handle = handle;
        this.setupWork = setupWork;
        this.defaults = defaults;
    }

    public static GroundProfileHandle resolve(Revision profile, Revision catalogueRevision,
        List<NamedMove> catalogue, List<String> selection, Settings settings, Limits limits,
        SetupLimits setup, NavigationOptions options) {
        if (catalogue.size() > limits.movementChoices()
            || selection.size() > limits.movementChoices()) {
            throw BindingFailures.inputLimit();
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
                wire.writeProfileKey(RgnNamedGroundMove.key(target), entry.key());
                MovementWire.write(RgnNamedGroundMove.movement(target), entry.movement());
            }
            MovementWire.requireSize(index, entryCount);
            index = 0;
            for (var key : selection) {
                wire.writeProfileKey(RgnSteeringKey.asSlice(keys, index++), key);
            }
            MovementWire.requireSize(index, selectedCount);
            var input = GroundProfileWire.settings(
                call, profile, catalogueRevision, settings, limits, setup);
            var result = call.allocate(ADDRESS);
            var work = call.allocate(JAVA_LONG);
            var status =
                NativeStatus.decode(RgnNative.rgnGroundProfileCreate(input, entries, entryCount,
                    keys, selectedCount, NavigationOptionsWire.write(call, options), result, work));
            if (status != Status.READY) {
                throw failure(status, work.get(JAVA_LONG, 0));
            }
            var handle = result.get(ADDRESS, 0);
            if (handle.equals(MemorySegment.NULL)) {
                throw new LinkageError("RGN returned no Ground profile handle");
            }
            try {
                return new NativeGroundProfileHandle(handle, work.get(JAVA_LONG, 0), defaults);
            } catch (Throwable error) {
                RgnNative.rgnGroundProfileDestroy(handle);
                throw error;
            }
        } catch (SteeringWire.Failure error) {
            throw failure(error.status, 0);
        }
    }

    /** Native setup work is separate from each plan's work counter. */
    public long setupWork() {
        return setupWork;
    }

    public NavigationPlan open(Attempt attempt, GroundHost host, AnchorValidator anchors) {
        return open(attempt, host, anchors, defaults);
    }

    public NavigationPlan open(
        Attempt attempt, GroundHost host, AnchorValidator anchors, AttemptLimits limits) {
        requireOwner();
        if (handle.equals(MemorySegment.NULL)) {
            throw new IllegalStateException("RGN Ground profile is closed");
        }

        if (opening)
            throw failure(Status.REENTRANT, 0);
        // Pin the opaque C resource across host collection encoding and callbacks.
        // O(1) state/work for this guard, no allocation or buffer; host/native
        // preparation costs and their bounded arrays remain separately accounted.
        opening = true;
        try {
            Objects.requireNonNull(host);
            var triangles = attempt.mesh().triangles();
            var geometry = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
            if (geometry.wireBytes() > limits.inputBytes()) {
                throw BindingFailures.inputLimit();
            }
            return NativePlan.open(false,
                (call, lifetime, callbacks, result, report)
                    -> RgnNative.rgnGroundProfileOpen(handle,
                        GroundProfileWire.request(call, attempt, limits), geometry.triangles(call),
                        geometry.triangleCount(),
                        GroundHostWire.write(call, host, lifetime, callbacks),
                        anchors == null ? MemorySegment.NULL : callbacks.anchor(anchors, call),
                        result, report));

        } finally {
            opening = false;
        }
    }

    @Override
    public void close() {
        requireOwner();
        if (opening)
            throw failure(Status.REENTRANT, 0);
        if (!handle.equals(MemorySegment.NULL)) {
            var status = NativeStatus.decode(RgnNative.rgnGroundProfileDestroy(handle));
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
