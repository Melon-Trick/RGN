// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.smoothing;

import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnSmoothingRegistryInput;
import rgn.internal.ffm.RgnSmoothingRegistryReport;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.search.SearchWire;
import rgn.motion.smoothing.SmoothingRegistry.Limits;
import rgn.motion.smoothing.SmoothingRegistry.Report;
import rgn.support.Status;

/** Registry DTO conversion only; no pass selection or calculation. */
public final class SmoothingRegistryWire {
    private SmoothingRegistryWire() {}
    public static MemorySegment input(SteeringWire wire, Limits limits) {
        var output = RgnSmoothingRegistryInput.allocate(wire);
        RgnSmoothingRegistryInput.maximumStrategies(output, limits.maximumStrategies());
        RgnSmoothingRegistryInput.maximumKeyBytes(output, limits.maximumKeyBytes());
        RgnSmoothingRegistryInput.maximumBytes(output, limits.maximumBytes());
        RgnSmoothingRegistryInput.work(output, limits.work());
        return output;
    }
    public static MemorySegment key(SteeringWire wire, String name, long maximumWireBytes) {
        var payload = new SearchWire.Payload(wire, maximumWireBytes - wire.used());
        var key = RgnSteeringKey.allocate(payload);
        payload.key(key, name, Long.MAX_VALUE);
        return key;
    }
    public static Report report(Status status, MemorySegment output, long wireBytes) {
        return new Report(status, RgnSmoothingRegistryReport.strategies(output),
                          RgnSmoothingRegistryReport.keyBytes(output),
                          RgnSmoothingRegistryReport.logicalBytes(output),
                          RgnSmoothingRegistryReport.work(output), wireBytes);
    }
}
