// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.ground;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.ffm.RgnGroundSample;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.navigation.ground.GroundHost;
import rgn.support.Status;

/** Domain sampling transport; uses its native owner's existing failure sink. */
public final class GroundHostWire {
    private GroundHostWire() {}

    public static MemorySegment write(
        Arena call, GroundHost host, Arena lifetime, HostCallbacks callbacks) {
        var output = callbacks.preparationHost(call, host::validate, lifetime);
        RgnGroundHost.sample(output, sampler(host::sample, lifetime, callbacks));
        return output;
    }

    public static MemorySegment sampler(Sampler host, Arena lifetime, HostCallbacks callbacks) {
        return RgnGroundSample.allocate(
            (user, polygon, point, output, available, work)
                -> sample(host, polygon, point, output, available, work, callbacks),
            lifetime);
    }

    private static int sample(Sampler host, int polygon, MemorySegment point, MemorySegment output,
        long available, MemorySegment work, HostCallbacks callbacks) {
        try {
            var result = host.sample(
                polygon, GeometryWire.point(point.reinterpret(RgnVec3.sizeof())), available);
            if (result.status() == Status.READY) {
                GeometryWire.write(output.reinterpret(RgnState.sizeof()), result.state());
            }
            return CallbackStatus.outcome(result.status(), result.work(), available, work);
        } catch (Throwable error) {
            return callbacks.failed(error);
        }
    }
}
