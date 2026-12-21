// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Objects;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.NativeTrajectory;
import rgn.support.Status;

/** Reusable, thread-confined storage for independent phase-local trajectory intervals.
 * Each query invalidates the previous prefix. Conditional subdivision stays scalar. */
public final class TrajectoryBounds {
    public record Report(Status status, MovementStatus detail, int completed) {}
    private final double[] times;
    private final double[] corners;
    private int size;
    private int completed;
    private boolean querying;

    /** O(capacity) storage, eight doubles per interval. No automatic growth. */
    public TrajectoryBounds(int capacity) {
        if (capacity < 0 || capacity > Integer.MAX_VALUE / 6)
            throw new IllegalArgumentException("Invalid interval capacity");
        times = new double[2 * capacity];
        corners = new double[6 * capacity];
    }

    private void invalidate() {
        if (querying)
            throw new IllegalStateException("Trajectory query in progress");
        completed = 0;
    }

    public TrajectoryBounds clear() {
        invalidate();
        size = 0;
        return this;
    }

    public TrajectoryBounds add(double begin, double end) {
        invalidate();
        if (size == times.length / 2)
            throw new IllegalStateException("Trajectory interval capacity exhausted");
        // Preserve request order. The trajectory validates each interval when reached.
        times[size * 2] = begin;
        times[size * 2 + 1] = end;
        ++size;
        return this;
    }

    /** Stops at the first failed interval. Never retains the borrowed trajectory. */
    public Report query(MovementTrajectory trajectory) {
        invalidate();
        Objects.requireNonNull(trajectory);
        if (!(trajectory instanceof NativeTrajectory path))
            return new Report(Status.UNSUPPORTED, MovementStatus.UNSUPPORTED, 0);
        querying = true;
        try {
            var report = path.queryBounds(size, times, corners);
            completed = report.completed();
            return report;
        } finally {
            querying = false;
        }
    }

    /** O(1) value copy from the most recent successful prefix, independent of later reuse. */
    public Bounds get(int index) {
        int start = 6 * Objects.checkIndex(index, completed);
        return new Bounds(corner(start), corner(start + 3));
    }

    private Vec3 corner(int offset) {
        return new Vec3(corners[offset], corners[offset + 1], corners[offset + 2]);
    }
}
