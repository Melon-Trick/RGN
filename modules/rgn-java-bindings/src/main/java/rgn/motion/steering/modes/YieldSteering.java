// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering.modes;

import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.NativePopulationGuidance;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Observed yield preference for one actor in a host-defined interaction. */
public final class YieldSteering {
    public enum Mode { APPROACH, GIVE_WAY, UNTIL_CLEAR }

    public enum Action { APPROACH, GIVE_WAY, HOLD, RESUME }

    /** Approach and give-way require a waiting point. Until-clear requires an empty one. */
    public record Directive(Revision interaction, Revision population, long yielding, long priority,
        Bounds conflict, Mode mode, boolean released, Optional<Vec3> waitingPoint) {}

    /** Hold radius at least the configured arrival radius. Clearance horizon covers the intended next phase. */
    public record Settings(double holdRadius, double clearanceHorizon) {}

    public record Request(Observation observed, int selfIndex, Revision expectedInteraction,
        Epoch epoch, Settings settings) {}

    /** Apply the chosen linear strategy with its target or terminal speed limit. */
    public record
        Guidance(String linearAlgorithm, Optional<Vec3> target, OptionalDouble terminalSpeedLimit) {
    }

    /** Resume leaves guidance empty and still requires the owner's physical admission. */
    public record
        Preference(Action action, Optional<Guidance> guidance, long possibleBlockers, Epoch epoch) {
    }

    public record
        Outcome(Status status, Optional<Preference> preference, long work, long wireBytes) {}

    private YieldSteering() {}

    public static Outcome evaluate(AvoidanceSnapshot snapshot, Directive directive, Request request,
                                   FixedLimits limits) {
        return NativePopulationGuidance.yield(NativePopulation.requireBuilt(snapshot), directive,
                                              request, limits);
    }
}
