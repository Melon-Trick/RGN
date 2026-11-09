// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.volume;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnVolumeClassify;
import rgn.internal.ffm.RgnVolumeHost;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeHost;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_INT;

/** Domain classification transport; retains no host memory or movement authority. */
public final class VolumeHostWire {
    private VolumeHostWire() {}

    public static MemorySegment volumeHost(
        Arena call, Arena validatorLifetime, HostCallbacks callback, VolumeHost host) {
        var output = RgnVolumeHost.allocate(call);
        RgnVolumeHost.classify(output, classifier(call, callback, host::classify));
        RgnVolumeHost.validate(output, callback.validator(host::validate, validatorLifetime));
        return output;
    }

    public static MemorySegment classifier(Arena call, HostCallbacks callback, Classifier host) {
        return RgnVolumeClassify.allocate(
            (user, bounds, region, available, work)
                -> classify(host, callback, bounds, region, available, work),
            call);
    }

    private static int classify(Classifier host, HostCallbacks callback, MemorySegment bounds,
        MemorySegment region, long available, MemorySegment work) {
        try {
            var result = host.classify(
                GeometryWire.bounds(bounds.reinterpret(RgnBounds.sizeof())), available);
            if (result.status() == Status.READY) {
                region.reinterpret(JAVA_INT.byteSize()).set(JAVA_INT, 0, region(result.region()));
            }
            return CallbackStatus.outcome(result.status(), result.work(), available, work);
        } catch (Throwable error) {
            return callback.failed(error);
        }
    }

    // Five closed ABI classifications: O(1), no allocation. Java ordering
    // never defines a wire value; null is refused by the enclosing callback.
    public static int region(Region value) {
        return switch (value) {
            case FREE -> RgnNative.rgnVolumeFree();
            case BLOCKED -> RgnNative.rgnVolumeBlocked();
            case MIXED -> RgnNative.rgnVolumeMixed();
            case UNKNOWN -> RgnNative.rgnVolumeUnknown();
            case MIXED_UNKNOWN -> RgnNative.rgnVolumeMixedUnknown();
        };
    }
}
