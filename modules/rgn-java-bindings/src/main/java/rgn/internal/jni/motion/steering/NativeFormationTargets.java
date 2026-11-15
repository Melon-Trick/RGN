// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.List;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.SteeringTargets.CollectionLimits;
import rgn.motion.steering.SteeringTargets.FormationAssignments;
import rgn.motion.steering.SteeringTargets.FormationFrame;
import rgn.motion.steering.SteeringTargets.FormationMemberAssignment;
import rgn.motion.steering.SteeringTargets.FormationPlacement;
import rgn.motion.steering.SteeringTargets.FormationRoster;
import rgn.motion.steering.SteeringTargets.FormationSlot;
import rgn.motion.steering.SteeringTargets.Outcome;
import rgn.movement.Observation;
import rgn.support.Revision;

/** Synchronous formation preferences on a borrowed JNI population. */
public final class NativeFormationTargets {
    private NativeFormationTargets() {}

    public static native Outcome<Target> center(NativePopulation population, FormationRoster roster,
                                                Epoch epoch, Revision expected,
                                                CollectionLimits limits);

    public static native Outcome<FormationPlacement>
    select(NativePopulation population, FormationFrame frame, FormationAssignments assignments,
           int bodyIndex, Observation observed, List<FormationSlot> candidates, double clearance,
           CollectionLimits limits);

    public static native Outcome<Target> assignedSlot(NativePopulation population,
                                                      FormationFrame frame,
                                                      FormationAssignments assignments,
                                                      int bodyIndex, long body,
                                                      CollectionLimits limits);

    public static native Outcome<Target> assignedMember(NativePopulation population,
                                                        FormationFrame frame,
                                                        FormationMemberAssignment assignment,
                                                        int bodyIndex, long body,
                                                        CollectionLimits limits);
}
