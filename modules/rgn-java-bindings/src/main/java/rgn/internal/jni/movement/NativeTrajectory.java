// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.lang.foreign.MemorySegment;
import rgn.geometry.Bounds;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementModel.Sample;
import rgn.movement.MovementTrajectory;
import rgn.movement.TrajectoryBounds.Report;
import rgn.support.Revision;

/** Borrowed physical query view. The arena ends before native scratch is reclaimed. */
public final class NativeTrajectory implements MovementTrajectory, AutoCloseable {
    private final NativeQueryContext context;
    private final Candidate candidate;
    NativeTrajectory(long token, Candidate candidate) {
        this.context = NativeQueryContext.open(token);
        this.candidate = candidate;
    }
    @Override
    public Revision source() {
        context.remainingWork();
        return candidate.source();
    }
    @Override
    public Revision model() {
        context.remainingWork();
        return candidate.phase().model();
    }
    @Override
    public long body() {
        context.remainingWork();
        return candidate.body();
    }
    @Override
    public double duration() {
        context.remainingWork();
        return candidate.phase().duration();
    }
    @Override
    public Query<Sample> sample(double elapsed) {
        return sampleValue(context.token(), elapsed);
    }
    @Override
    public Query<Bounds> bounds(double begin, double end) {
        return boundsValue(context.token(), begin, end);
    }
    @Override
    public Query<Check> checkAnchorBoundary(AnchorBoundary boundary) {
        return boundaryValue(context.token(), boundary);
    }
    @Override
    public long remainingWork() {
        return context.remainingWork();
    }
    @Override
    public boolean consume(long credits) {
        return context.consume(credits);
    }
    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        return context.allocate(bytes, alignment);
    }
    @Override
    public void close() {
        context.close();
    }
    public Report queryBounds(int count, double[] times, double[] corners) {
        return queryBoundsValue(context.token(), count, times, corners);
    }
    private static native Report queryBoundsValue(long token, int count, double[] times,
                                                  double[] corners);
    private static native Query<Sample> sampleValue(long token, double elapsed);
    private static native Query<Bounds> boundsValue(long token, double begin, double end);
    private static native Query<Check> boundaryValue(long token, AnchorBoundary boundary);
}
