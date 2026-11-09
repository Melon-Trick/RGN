// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import java.lang.foreign.MemorySegment;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.internal.ffm.RgnTriangle;
import rgn.support.Revision;
import rgn.movement.State;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnVec3;

/** Internal fixed-layout value conversions. No arena, handle or host object is retained. */
public final class GeometryWire {
    private GeometryWire() {}

    public static void write(MemorySegment output, Vec3 value) {
        RgnVec3.x(output, value.x());
        RgnVec3.y(output, value.y());
        RgnVec3.z(output, value.z());
    }

    public static void write(MemorySegment output, Revision value) {
        RgnRevision.identity(output, value.identity());
        RgnRevision.revision(output, value.revision());
    }

    public static Revision revision(MemorySegment value) {
        return new Revision(RgnRevision.identity(value), RgnRevision.revision(value));
    }

    public static void write(MemorySegment output, State value) {
        write(RgnState.position(output), value.position());
        write(RgnState.velocity(output), value.velocity());
        RgnState.hasSupport(output, value.support().isPresent() ? 1 : 0);
        RgnState.support(output, value.support().orElse(0));
        RgnState.hostState(output, value.hostState());
    }

    public static void write(MemorySegment output, Bounds value) {
        write(RgnBounds.minimum(output), value.minimum());
        write(RgnBounds.maximum(output), value.maximum());
    }

    public static Vec3 point(MemorySegment value) {
        return new Vec3(RgnVec3.x(value), RgnVec3.y(value), RgnVec3.z(value));
    }

    public static Bounds bounds(MemorySegment value) {
        return new Bounds(point(RgnBounds.minimum(value)), point(RgnBounds.maximum(value)));
    }

    public static State state(MemorySegment value) {
        var support = RgnState.hasSupport(value) == 0 ? OptionalLong.empty()
                                                      : OptionalLong.of(RgnState.support(value));
        return new State(point(RgnState.position(value)), point(RgnState.velocity(value)), support,
            RgnState.hostState(value));
    }

    public static void write(MemorySegment output, Triangle value) {
        write(RgnTriangle.a(output), value.a());
        write(RgnTriangle.b(output), value.b());
        write(RgnTriangle.c(output), value.c());
    }
}
