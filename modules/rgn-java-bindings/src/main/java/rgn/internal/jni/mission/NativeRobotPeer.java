// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import java.util.Optional;
import java.util.function.LongFunction;
import rgn.internal.jni.navigation.execution.BoundStop;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.execution.NativeStop;
import rgn.internal.jni.support.NativeOwner;
import rgn.mission.Robot;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.NavigationStop;
import rgn.support.Revision;

abstract class NativeRobotPeer extends NativeOwner {
    NativeRobotPeer(long handle) { super(handle); }

    final <Result> Result call(LongFunction<Result> operation) {
        long handle = enter();
        try {
            return operation.apply(handle);
        } finally {
            leave();
        }
    }

    static void requireWork(long work) {
        if (work < 0)
            throw new IllegalArgumentException("Negative Robot work");
    }
    public final Optional<Robot.Navigation> navigation() {
        return call(
            handle -> navigationValue(handle).map(NativeRobot.NavigationValue::publicValue));
    }
    public final Optional<NavigationStop> stopped(NavigationStop.Limits limits) {
        return call(
            handle -> BoundStop.fromBuild(stoppedValue(handle, limits.maximumNativeBytes())));
    }
    public final Optional<MovementExecution.Command> pendingMovement() {
        return call(handle -> pendingValue(handle).map(ExecutionValues::command));
    }
    public final MovementExecution.SampleResult samplePending(long sequence, Revision source,
                                                              long work, long scratchBytes) {
        Objects.requireNonNull(source);
        var limits = new NativeExecution.SamplingLimits(work, scratchBytes);
        return call(
            handle -> ExecutionValues.samples(samplesValue(handle, sequence, source, limits)));
    }
    public final Robot.MovementUpdate receiveMovement(MovementExecution.Receipt receipt,
                                                      long work) {
        requireWork(work);
        Objects.requireNonNull(receipt);
        return call(
            handle -> receiveValue(handle, ExecutionValues.receipt(receipt), work).update());
    }

    private static native Optional<NativeRobot.NavigationValue> navigationValue(long handle);
    private static native NativeStop.Build stoppedValue(long handle, long maximumBytes);
    private static native Optional<NativeExecution.Command> pendingValue(long handle);
    private static native NativeExecution.Samples
    samplesValue(long handle, long sequence, Revision source,
                 NativeExecution.SamplingLimits limits);
    private static native NativeRobot.MovementValue
    receiveValue(long handle, NativeExecution.Receipt receipt, long work);
}
