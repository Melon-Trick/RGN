// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.util.Optional;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.modes.SideSteering.Guide;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.motion.steering.modes.SideSteering.Side;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Local traffic preferences from an immutable observed population. */
public final class TrafficSteering {
    public enum Stage { SHIFT_TO_PASS, PASS, RETURN_TO_LANE, MATCH_FLOW, JOIN_FLOW }

    public record Request(Observation observed, int selfIndex, Guide guide, GuideEpoch expected,
        Revision population) {}

    public record Overtake(int slower, Side side, double cruiseSpeed, double minimumSpeedAdvantage,
        double returnGap, double minimumOffset, double clearance) {}

    /** Both opening ends are snapshot indices. The next physical phase must fit inside horizon. */
    public record Merge(int front, int rear, double minimumGap, double maximumSpeed,
        double speedTolerance, double horizon) {}

    public record Preference(Stage stage, Drive drive, Optional<PlaneCorrection> normal) {}

    public record Outcome(
        Status status, Issue issue, Optional<Preference> preference, long work, long wireBytes) {}

    private TrafficSteering() {}

    public static Outcome overtake(AvoidanceSnapshot snapshot, Request request, Overtake maneuver,
                                   FixedLimits limits) {
        return NativePopulationGuidance.overtake(NativePopulation.requireBuilt(snapshot), request,
                                                 maneuver, limits);
    }

    public static Outcome merge(AvoidanceSnapshot snapshot, Request request, Merge maneuver,
                                FixedLimits limits) {
        return NativePopulationGuidance.merge(NativePopulation.requireBuilt(snapshot), request,
                                              maneuver, limits);
    }
}
