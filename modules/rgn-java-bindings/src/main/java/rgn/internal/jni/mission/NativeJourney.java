// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Status;

final class NativeJourney extends NativeRobotPeer implements RobotJourney {
    private NativeJourney(long handle) { super(handle); }

    private record
        Tick(MissionStatus status, Phase phase, MovementExecution.Event event, Status navigation,
             Optional<NativeExecution.Command> command, Optional<Throwable> cause) {
        Step publicValue() {
            return new Step(status, phase, event, navigation, command.map(ExecutionValues::command),
                            cause);
        }
    }

    @Override
    public Step tick(long nowNanos, Observation observation, double step, long work,
                     Optional<Robot.Avoidance> avoidance) {
        return drive(nowNanos, observation, step, work, avoidance, null);
    }

    @Override
    public RobotTrace.Status startRecording(RobotTrace.Scenario scenario, RobotTrace.Limits limits) {
        return call(handle -> NativeTrace.start(handle, Objects.requireNonNull(scenario),
                                                Objects.requireNonNull(limits)));
    }
    @Override
    public Step tickRecorded(long nowNanos, Observation observation, double step, long work,
                             Optional<Robot.Avoidance> avoidance, byte[] events) {
        return drive(nowNanos, observation, step, work, avoidance, Objects.requireNonNull(events));
    }
    @Override
    public void missingTraceInput() {
        call(handle -> {
            NativeTrace.missing(handle);
            return null;
        });
    }
    @Override
    public RobotTrace.Capture capture() {
        return call(NativeTrace::capture);
    }

    private Step drive(long nowNanos, Observation observation, double step, long work,
                       Optional<Robot.Avoidance> avoidance, byte[] events) {
        requireWork(work);
        Objects.requireNonNull(observation);
        Objects.requireNonNull(avoidance);
        return call(handle
                    -> tickValue(handle, nowNanos, observation, step, work,
                                 NativeRobot.neighbors(avoidance),
                                 avoidance.map(Robot.Avoidance::maximumInputBytes).orElse(0L), events)
                           .publicValue());
    }

    @Override
    public void cancel() {
        long handle = enter();
        try {
            cancelValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public boolean finished() {
        return call(NativeJourney::finishedValue);
    }
    @Override
    public Phase phase() {
        return call(NativeJourney::phaseValue);
    }
    @Override
    public MissionStatus failure() {
        return call(NativeJourney::failureValue);
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }

    static native Open open(long owner, long body, NativeProfile profile, NativeContext context,
                            NativeRobotBuilder.Regional regional, RobotHost host,
                            MissionValue destination, Limits limits, long work,
                            long startNanos, Actuation actuation);
    private static native Tick tickValue(long handle, long nowNanos, Observation observation,
                                         double step, long work,
                                         NativeAvoidance.Independent neighbors, long maximumBytes,
                                         byte[] events);
    private static native void cancelValue(long handle);
    private static native boolean finishedValue(long handle);
    private static native Phase phaseValue(long handle);
    private static native MissionStatus failureValue(long handle);
    private static native void destroyValue(long handle);
}
