// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.lang.foreign.MemorySegment;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.MovementWorld;
import rgn.support.QueryContext;

/** One borrowed callback grant and optional candidate-world view, never an owner. */
final class NativeMovementCall implements QueryContext, MovementWorld.View, AutoCloseable {
    private final NativeQueryContext context;
    NativeMovementCall(long token) { context = NativeQueryContext.open(token); }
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
    public MovementWorld.Metadata metadata() {
        return NativeMovementCallbacks.metadata(context.token());
    }
    @Override
    public MovementWorld.PoseSample samplePose(double elapsed) {
        return NativeMovementCallbacks.samplePose(context.token(), elapsed);
    }
    @Override
    public void close() {
        context.close();
    }
}
