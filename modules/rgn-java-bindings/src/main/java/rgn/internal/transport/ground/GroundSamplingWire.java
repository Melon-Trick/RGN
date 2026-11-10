// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.ground;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import rgn.internal.ffm.RgnAcquireGroundSampling;
import rgn.internal.ffm.RgnGroundSamplingProvider;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSampleGroundStates;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Body/policy callback adaptation only. No sampler cache, graph or navigation calculation. */
public final class GroundSamplingWire {
    private GroundSamplingWire() {}
    public static MemorySegment write(SegmentAllocator wire,
                                      Arena lifetime,
                                      HostCallbacks callbacks,
                                      GroundSamplingProvider host,
                                      GroundSamplingProvider.Limits caps) {
        var out = RgnGroundSamplingProvider.allocate(wire);
        var acquire = RgnAcquireGroundSampling.allocate((user, body, policy, available, work) -> {
            try {
                var result = host.acquire(body, available);
                int status =
                    CallbackStatus.outcome(result.status(), result.work(), available, work);
                if (status == NativeStatus.encode(Status.READY))
                    GeometryWire.write(policy.reinterpret(RgnRevision.sizeof()), result.policy());
                return status;
            } catch (Throwable error) {
                return callbacks.failed(error);
            }
        }, lifetime);
        var sample = RgnSampleGroundStates.allocate(
            (user, body, policy, polygon, point, states, capacity, count, available, work)
                -> {
                try {
                    var result =
                        host.sample(body,
                                    GeometryWire.revision(policy.reinterpret(RgnRevision.sizeof())),
                                    polygon,
                                    GeometryWire.point(point.reinterpret(RgnVec3.sizeof())),
                                    capacity,
                                    available);
                    int status =
                        CallbackStatus.outcome(result.status(), result.work(), available, work);
                    if (status != NativeStatus.encode(Status.READY))
                        return status;
                    int size = result.states().size();
                    if (size > capacity)
                        return NativeStatus.encode(Status.CALLBACK_FAILURE);
                    // M states: O(M) encoding into C's bounded buffer, O(1) extra Java
                    // references. The host list and FFM segment controls are excluded.
                    var buffer =
                        states.reinterpret(Math.multiplyExact((long)size, RgnState.sizeof()));
                    int index = 0;
                    for (var state : result.states()) {
                        if (index >= size)
                            return NativeStatus.encode(Status.CALLBACK_FAILURE);
                        var record = RgnState.asSlice(buffer, index++);
                        GeometryWire.write(record, state);
                        RgnState.reserved(record, 0);
                    }
                    if (index != size)
                        return NativeStatus.encode(Status.CALLBACK_FAILURE);
                    count.reinterpret(JAVA_LONG.byteSize()).set(JAVA_LONG, 0, size);
                    return status;
                } catch (Throwable error) {
                    return callbacks.failed(error);
                }
            },
            lifetime);
        RgnGroundSamplingProvider.acquirePolicy(out, acquire);
        RgnGroundSamplingProvider.sample(out, sample);
        RgnGroundSamplingProvider.maximumStatesPerSample(out, caps.maximumStatesPerSample());
        RgnGroundSamplingProvider.maximumConversionBytes(out, caps.maximumConversionBytes());
        return out;
    }
}
