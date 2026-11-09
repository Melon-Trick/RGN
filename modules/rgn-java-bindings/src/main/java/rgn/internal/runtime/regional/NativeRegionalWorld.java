// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.regional;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.regional.RegionalWorld;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Owner-thread validator shared by windows that can transfer to one authority. */
public final class NativeRegionalWorld implements RegionalWorld {
    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final MemorySegment handle;
    private final HostCallbacks callbacks;

    private NativeRegionalWorld(Arena lifetime, MemorySegment handle, HostCallbacks callbacks) {
        this.lifetime = lifetime;
        this.handle = handle;
        this.callbacks = callbacks;
    }

    public static RegionalWorld open(Path library, Revision revision, Vec3 gravity,
        MovementValidator validator) throws IOException {
        NativeLibrary.load(library);
        return open(revision, gravity, validator);
    }

    /** Open with the RGN library already loaded. */
    public static RegionalWorld open(Revision revision, Vec3 gravity, MovementValidator validator) {
        Objects.requireNonNull(validator);
        var lifetime = Arena.ofConfined();
        var callbacks = new HostCallbacks();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var source = RgnRevision.allocate(call);
            var acceleration = RgnVec3.allocate(call);
            GeometryWire.write(source, revision);
            GeometryWire.write(acceleration, gravity);
            var output = call.allocate(ADDRESS);
            var status = NativeStatus.decode(RgnNative.rgnRegionalWorldCreate(source, acceleration,
                callbacks.preparationHost(call, validator, lifetime), output));
            handle = output.get(ADDRESS, 0);
            if (status != Status.READY) {
                throw failure(status);
            }
            var world = new NativeRegionalWorld(lifetime, handle, callbacks);
            transferred = true;
            return world;
        } finally {
            if (!transferred) {
                if (!handle.equals(MemorySegment.NULL)) {
                    RgnNative.rgnRegionalWorldDestroy(handle);
                }
                lifetime.close();
            }
        }
    }

    /** Accept only a world whose handle and callbacks this native backend owns. */
    static NativeRegionalWorld require(RegionalWorld world) {
        Objects.requireNonNull(world);
        if (world instanceof NativeRegionalWorld nativeWorld) {
            return nativeWorld;
        }
        throw new IllegalArgumentException("Regional world is not owned by the RGN native backend");
    }

    MemorySegment handle() {
        requireOwner();
        if (!lifetime.scope().isAlive()) {
            throw new IllegalStateException("RGN regional world is closed");
        }
        return handle;
    }

    HostCallbacks callbacks() {
        return callbacks;
    }

    private void requireOwner() {
        if (Thread.currentThread() != owner) {
            throw new WrongThreadException("RGN regional world belongs to another thread");
        }
    }

    private static PlanningException failure(Status status) {
        return new PlanningException(new Report(status, 0, 0, 0, 0), null);
    }

    /** Native plans retain the validator. Close them before closing the world. */
    @Override
    public void close() {
        requireOwner();
        if (!lifetime.scope().isAlive()) {
            return;
        }
        var status = NativeStatus.decode(RgnNative.rgnRegionalWorldDestroy(handle));
        if (status != Status.READY) {
            throw failure(status);
        }
        lifetime.close();
    }
}
