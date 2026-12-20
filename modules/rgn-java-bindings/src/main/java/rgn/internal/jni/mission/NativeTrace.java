// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.movement.Observation;

/** Synchronous transfer only. The native cursor owns record order and all comparisons. */
public final class NativeTrace {
    private NativeTrace() {}

    private record Frame(boolean cancel, NativeAvoidance.Independent neighbors, long maximumBytes) {}

    private static Frame restore(RobotTrace.Restore host, long now, Observation current,
                                 double step, byte[] events) {
        var restored = Objects.requireNonNull(host.beforeTick(now, current, step, events));
        if (restored.isEmpty())
            return null;
        var input = restored.orElseThrow();
        return new Frame(input.cancel(), NativeRobot.neighbors(input.avoidance()),
                         input.avoidance().map(Robot.Avoidance::maximumInputBytes).orElse(0L));
    }

    public static native RobotTrace.Header inspect(byte[] bytes, int maximumBytes);
    static native RobotTrace.Status start(long handle, RobotTrace.Scenario scenario,
                                          RobotTrace.Limits limits);
    static native RobotTrace.Capture capture(long handle);
    static native void missing(long handle);
    static native RobotTrace.Report replay(long owner, long body, NativeProfile profile,
                                           NativeContext context, NativeRobotBuilder.Regional regional,
                                           RobotHost host, MissionValue destination,
                                           RobotJourney.Limits limits, long work,
                                           long startNanos, RobotTrace.Replay input);
}
