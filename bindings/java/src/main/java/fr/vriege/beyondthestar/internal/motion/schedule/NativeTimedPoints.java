package fr.vriege.beyondthestar.internal.motion.schedule;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Shared decoding for reservation and MAPF schedules. */
public final class NativeTimedPoints {
    private NativeTimedPoints() {}

    public static MemorySegment write(Arena arena, List<TimedPoint> points) {
        var data = arena.allocate(Math.max(1L, Math.multiplyExact((long) points.size(), NativeAbi.TimedPoint.SIZE)), 8);
        for (int i = 0; i < points.size(); ++i) {
            long offset = (long) i * NativeAbi.TimedPoint.SIZE;
            NativeGeometry.writeVec3(
                    data, offset + NativeAbi.TimedPoint.POSITION, points.get(i).position());
            data.set(
                    JAVA_DOUBLE,
                    offset + NativeAbi.TimedPoint.SECONDS,
                    points.get(i).seconds());
        }
        return data;
    }

    public static List<TimedPoint> read(MemorySegment data, long count) {
        int size = Math.toIntExact(count);
        if (size < 0 || Math.multiplyExact(count, NativeAbi.TimedPoint.SIZE) > data.byteSize())
            throw new IllegalArgumentException("invalid timed point range");
        var points = new ArrayList<TimedPoint>(size);
        for (int i = 0; i < size; ++i) {
            long offset = (long) i * NativeAbi.TimedPoint.SIZE;
            points.add(new TimedPoint(
                    NativeGeometry.readVec3(data, offset + NativeAbi.TimedPoint.POSITION),
                    data.get(JAVA_DOUBLE, offset + NativeAbi.TimedPoint.SECONDS)));
        }
        return points;
    }
}
