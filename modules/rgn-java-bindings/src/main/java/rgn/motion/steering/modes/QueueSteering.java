// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Longitudinal steering preference for a host-published local queue. */
public final class QueueSteering {
    /** Snapshot indices for the host order at rank and rank - 1. The head ignores the latter. */
    public record
        Link(Revision order, Revision population, int count, int selfIndex, int predecessorIndex) {}

    public record Settings(double minimumGap, double timeHeadway, double responseTime,
        double maximumSpeed, double brakingDeceleration) {}

    public record Request(Observation observed, int rank, Revision expectedOrder, Epoch epoch,
        Vec3 forward, Settings settings) {}

    /** Apply the velocity and terminal speed limit together at this epoch. */
    public record Preference(
        long predecessor, double gap, Vec3 velocity, double terminalSpeedLimit, Epoch epoch) {}

    public record Outcome(
        Status status, Issue issue, Optional<Preference> preference, long work, long wireBytes) {}

    private QueueSteering() {}

    /** READY with an empty preference means the head keeps its own guidance. */
    public static Outcome evaluate(AvoidanceSnapshot snapshot, Link link, Request request,
                                   FixedLimits limits) {
        return NativePopulationGuidance.queue(NativePopulation.requireBuilt(snapshot), link,
                                              request, limits);
    }
}
