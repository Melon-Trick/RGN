package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

import fr.vriege.beyondthestar.navigation.coordination.TimedPoint;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Shared decoding for reservation and MAPF schedules. */
public final class NativeTimedPoints {
    private NativeTimedPoints() {}

    public static List<TimedPoint> read(MemorySegment data, long count) {
        int size = Math.toIntExact(count);
        if (size < 0 || Math.multiplyExact(count, NativeAbi.TimedPoint.SIZE) > data.byteSize())
            throw new IllegalArgumentException("invalid timed point range");
        var points = new ArrayList<TimedPoint>(size);
        for (int i = 0; i < size; ++i) {
            long offset = (long) i * NativeAbi.TimedPoint.SIZE;
            points.add(new TimedPoint(
                    NativeMemory.readVec3(data, offset + NativeAbi.TimedPoint.POSITION),
                    data.get(JAVA_DOUBLE, offset + NativeAbi.TimedPoint.SECONDS)));
        }
        return points;
    }
}
