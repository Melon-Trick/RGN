// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.util.List;
import java.util.Optional;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.motion.steering.BoundSteeringTargets;
import rgn.internal.jni.motion.steering.NativeFormationTargets;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.steering.Steering.Direction;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Lead;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.Target;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Synchronous target proposals from host observations, with no retained world state. */
public final class SteeringTargets {
    public record FixedLimits(long maximumWireBytes, long work) {
        public FixedLimits {
            if (maximumWireBytes < 0 || work < 0) {
                throw new IllegalArgumentException("Steering target limits must be nonnegative");
            }
        }
    }

    public record CollectionLimits(
        long maximumEntries, long maximumWireBytes, long maximumConversionBytes, long work) {
        public CollectionLimits {
            if (maximumEntries < 0 || maximumWireBytes < 0 || maximumConversionBytes < 0
                || work < 0) {
                throw new IllegalArgumentException("Steering target limits must be nonnegative");
            }
        }
    }

    public record Outcome<T>(Status status, Issue issue, Optional<T> target, long work,
        long wireBytes, long conversionPeakBytes) {}

    public record PredictedMotion(Vec3 position, Vec3 velocity, double anticipation) {}
    public record Interception(Vec3 position, double duration) {}
    public record LocalPose(Vec3 offset, Vec3 forward, Vec3 upHint) {}
    public record Pose(Target translation, FacingObservation attitude) {}
    public record TrailSample(Vec3 position, double time) {}
    public record Trail(
        List<TrailSample> samples, Revision frame, Revision observation, double advanceSpeed) {}
    public record
        TrailSettings(double distanceBehind, double maximumAge, double maximumSegmentLength) {}
    public enum RegionRelation { INSIDE, OUTSIDE }
    public record Region(Vec3 position, RegionRelation relation, List<Vec3> candidates, Epoch epoch,
        Revision observation) {}
    public record Destinations(List<Vec3> points, Epoch epoch, Revision observation) {}
    public record WanderSettings(double speed, double maximumTurn) {}
    public record RandomPoint(long index, Target observation) {}

    /** Zero means unassigned in the assignment table. The offset is frame-local. */
    public record FormationSlot(long identity, Vec3 offset) {}

    /** Borrowed assignments in snapshot actor order, stable for the duration of an invocation. */
    public record
        FormationAssignments(Revision formation, Revision population, List<FormationSlot> slots) {}

    /** One host assignment at the requested index, with the size of its full table. */
    public record FormationMemberAssignment(
        Revision formation, Revision population, int count, FormationSlot slot) {}

    /** Snapshot-local actor indices in strictly increasing order, borrowed for one call. */
    public record FormationRoster(Revision formation, Revision population, List<Integer> indices) {}

    public record FormationFrame(Frame frame, Epoch epoch, Revision formation) {}

    public record FormationPlacement(long slot, Target observation, Epoch epoch, Revision formation,
        Revision population, Revision world, long body, long observationVersion) {
        /** Check freshness under the host's serialized assignment publication. */
        public boolean matches(Epoch currentEpoch, Revision currentFormation,
            Revision currentPopulation, Observation observed) {
            return epoch.frame().equals(currentEpoch.frame()) && epoch.time() == currentEpoch.time()
                && formation.equals(currentFormation) && population.equals(currentPopulation)
                && world.equals(observed.source()) && body == observed.body()
                && observationVersion == observed.version() && epoch.time() == observed.time();
        }
    }

    /** Seed and offset are unsigned 64-bit bit patterns. The host owns progression. */
    public record Sample(long seed, long offset) {}

    /** Keep nextOffset only when the host accepts and settles the intended movement. */
    public record Exploration<T>(Outcome<T> outcome, long nextOffset) {}

    /** Stateless target service; all calculations and grants remain native. */
    public SteeringTargets() {}

    public Outcome<PredictedMotion> predictLead(Target target, Epoch epoch, Lead lead,
                                                PredictionSettings settings, FixedLimits limits) {
        return BoundSteeringTargets.predictLead(target, epoch, lead, settings, limits.work(),
                                                limits.maximumWireBytes());
    }

    /** A null epoch is allowed for a static target. */
    public Outcome<Interception> intercept(Vec3 observer, Target target, Epoch epoch,
                                           double maximumSpeed, double horizon,
                                           FixedLimits limits) {
        return BoundSteeringTargets.intercept(observer, target, epoch, maximumSpeed, horizon,
                                              limits.work(), limits.maximumWireBytes());
    }

    public Outcome<Target> offset(Frame frame, Vec3 localOffset, Epoch expected,
                                  FixedLimits limits) {
        return BoundSteeringTargets.offset(frame, localOffset, expected, limits.work(),
                                           limits.maximumWireBytes());
    }

    /** Resolve the sampled center and velocity. ABSENT means the roster is empty. */
    public Outcome<Target> formationCenter(AvoidanceSnapshot snapshot, FormationRoster roster,
                                           Epoch epoch, Revision expectedFormation,
                                           CollectionLimits limits) {
        return NativeFormationTargets.center(NativePopulation.requireBuilt(snapshot), roster, epoch,
                                             expectedFormation, limits);
    }

    /** Propose a sampled free endpoint from candidates in strictly increasing unsigned identity order. */
    public Outcome<FormationPlacement>
    selectFormationSlot(AvoidanceSnapshot snapshot, FormationFrame frame,
                        FormationAssignments assignments, int bodyIndex, Observation observed,
                        List<FormationSlot> candidates, double clearance, CollectionLimits limits) {
        return NativeFormationTargets.select(NativePopulation.requireBuilt(snapshot), frame,
                                             assignments, bodyIndex, observed, candidates,
                                             clearance, limits);
    }

    /**
     * Resolve the published assignment to a target preference. ABSENT means unassigned.
     * Reads one list entry. Indexed access is constant for a random-access table.
     */
    public Outcome<Target> assignedFormationSlot(AvoidanceSnapshot snapshot, FormationFrame frame,
                                                 FormationAssignments assignments, int bodyIndex,
                                                 long body, CollectionLimits limits) {
        return NativeFormationTargets.assignedSlot(NativePopulation.requireBuilt(snapshot), frame,
                                                   assignments, bodyIndex, body, limits);
    }

    /** Resolve one entry already read by the host, without traversing an assignment list. */
    public Outcome<Target> assignedFormationMember(AvoidanceSnapshot snapshot, FormationFrame frame,
                                                   FormationMemberAssignment assignment,
                                                   int bodyIndex, long body,
                                                   CollectionLimits limits) {
        return NativeFormationTargets.assignedMember(NativePopulation.requireBuilt(snapshot), frame,
                                                     assignment, bodyIndex, body, limits);
    }

    public Outcome<Pose> pose(Frame frame, LocalPose local, Epoch expected, FixedLimits limits) {
        return BoundSteeringTargets.pose(frame, local, expected, limits.work(),
                                         limits.maximumWireBytes());
    }

    public Outcome<Target> trail(Trail trail, Epoch expected, TrailSettings settings,
                                 CollectionLimits limits) {
        return BoundSteeringTargets.trail(trail, expected, settings, limits);
    }

    /** Inside observations ignore the candidate list. Outside observations borrow it for this call. */
    public Outcome<Target> region(Region region, Vec3 observedPosition, Epoch expected,
                                  CollectionLimits limits) {
        return BoundSteeringTargets.region(region, observedPosition, expected, limits);
    }

    public Exploration<Direction> wander(Vec3 heading, Vec3 planeNormal, WanderSettings settings,
                                         Sample sample, FixedLimits limits) {
        return BoundSteeringTargets.wander(heading, planeNormal, settings, sample, limits);
    }

    public Exploration<RandomPoint> randomPoint(Destinations destinations, Epoch expected,
                                                Sample sample, CollectionLimits limits) {
        return BoundSteeringTargets.randomPoint(destinations, expected, sample, limits);
    }
}
