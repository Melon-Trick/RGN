// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.following;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.ffm.RgnAcquireFollowingProgram;
import rgn.internal.ffm.RgnFollowingProgramFrame;
import rgn.internal.ffm.RgnFollowingProgramObservation;
import rgn.internal.ffm.RgnFollowingProgramQuery;
import rgn.internal.ffm.RgnFollowingProgramSource;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.steering.SteeringProgramWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.PathFollowing.ProgramQuery;
import rgn.motion.following.PathFollowing.ProgramSource;
import rgn.support.Status;

/** Callback stubs retained by the admitted plan/session. */
public final class FollowingProgramWire implements AutoCloseable {
    private final Arena lifetime = Arena.ofConfined();
    private final ProgramSource source;
    private final HostCallbacks callbacks;
    private Arena payload;

    public FollowingProgramWire(ProgramSource source, HostCallbacks callbacks) {
        this.source = source;
        this.callbacks = callbacks;
    }

    MemorySegment descriptor(SteeringWire wire) {
        var descriptor = RgnFollowingProgramSource.allocate(wire);
        RgnFollowingProgramSource.frame(
            descriptor, RgnFollowingProgramFrame.allocate(this::frame, lifetime));
        RgnFollowingProgramSource.acquire(
            descriptor, RgnAcquireFollowingProgram.allocate(this::acquire, lifetime));
        return descriptor;
    }

    private void frame(MemorySegment user, MemorySegment output) {
        try {
            GeometryWire.write(output.reinterpret(RgnRevision.sizeof()),
                               Objects.requireNonNull(source.callbacks().frame()));
        } catch (Throwable error) {
            callbacks.failed(error);
        }
    }

    private int acquire(MemorySegment user, MemorySegment input, MemorySegment recipe,
                        long remaining, MemorySegment spent, MemorySegment issue,
                        MemorySegment result) {
        try {
            if (payload != null) {
                payload.close();
                payload = null;
            }
            // The previous selection was decoded synchronously. Retain one
            // bounded payload, with O(1) live arenas regardless of route length.
            payload = Arena.ofConfined();
            var bytes = source.maximumObservationBytes();
            var wire = new SteeringWire(payload, bytes, bytes);
            var nativeQuery = input.reinterpret(RgnFollowingProgramQuery.sizeof());
            var output = result.reinterpret(RgnFollowingProgramObservation.sizeof());
            var query = new ProgramQuery(
                MovementWire.observation(RgnFollowingProgramQuery.observed(nativeQuery)),
                SteeringWire.readEpoch(RgnFollowingProgramQuery.epoch(nativeQuery)),
                GeometryWire.point(RgnFollowingProgramQuery.guidePoint(nativeQuery)),
                RgnFollowingProgramQuery.duration(nativeQuery),
                RgnFollowingProgramQuery.phase(nativeQuery));
            var acquisition = new SteeringProgramWire(wire, selected -> {
                var observation = source.callbacks().acquire(query, selected);
                if (observation.value().status() == Status.READY) {
                    RgnFollowingProgramObservation.body(output, observation.body());
                    RgnFollowingProgramObservation.version(output, observation.version());
                    GeometryWire.write(RgnFollowingProgramObservation.source(output),
                                       observation.source());
                    SteeringWire.writeEpoch(RgnFollowingProgramObservation.epoch(output),
                                            observation.epoch());
                }
                return observation.value();
            });
            int status = acquisition.acquire(
                user, RgnFollowingProgramQuery.branch(nativeQuery), recipe, remaining, spent, issue,
                RgnFollowingProgramObservation.composition(output));
            acquisition.callbackFailure().ifPresent(callbacks::failed);
            return status;
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }

    @Override
    public void close() {
        if (payload != null) {
            payload.close();
            payload = null;
        }
        lifetime.close();
    }
}
