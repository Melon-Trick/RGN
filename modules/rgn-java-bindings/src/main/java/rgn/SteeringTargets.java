// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemoryLayout;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.List;
import java.util.Optional;
import java.util.function.BiConsumer;
import java.util.function.BiFunction;
import java.util.function.Function;
import java.util.function.IntFunction;
import java.util.function.Supplier;
import rgn.GroundExecution.Observation;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnFormationCenterInput;
import rgn.internal.ffm.RgnFormationInput;
import rgn.internal.ffm.RgnFormationPlacementReport;
import rgn.internal.ffm.RgnFormationSlot;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnSteeringDestinationInput;
import rgn.internal.ffm.RgnSteeringDirection;
import rgn.internal.ffm.RgnSteeringExplorationSample;
import rgn.internal.ffm.RgnSteeringInterceptionReport;
import rgn.internal.ffm.RgnSteeringLeadReport;
import rgn.internal.ffm.RgnSteeringLocalPose;
import rgn.internal.ffm.RgnSteeringOwnedTarget;
import rgn.internal.ffm.RgnSteeringPoseReport;
import rgn.internal.ffm.RgnSteeringRandomPointReport;
import rgn.internal.ffm.RgnSteeringRegionInput;
import rgn.internal.ffm.RgnSteeringTargetDiagnostics;
import rgn.internal.ffm.RgnSteeringTargetLimits;
import rgn.internal.ffm.RgnSteeringTargetMotion;
import rgn.internal.ffm.RgnSteeringTargetReport;
import rgn.internal.ffm.RgnSteeringTrailInput;
import rgn.internal.ffm.RgnSteeringTrailSample;
import rgn.internal.ffm.RgnSteeringWanderInput;
import rgn.internal.ffm.RgnSteeringWanderReport;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.steering.Steering.Direction;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Lead;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.TimeModel;
import rgn.motion.steering.Steering;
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

    public record CollectionLimits(long maximumEntries, long maximumWireBytes,
                                   long maximumConversionBytes, long work) {
        public CollectionLimits {
            if (maximumEntries < 0 || maximumWireBytes < 0 || maximumConversionBytes < 0 || work < 0) {
                throw new IllegalArgumentException("Steering target limits must be nonnegative");
            }
        }
    }

    public record Outcome<T>(Status status, Issue issue, Optional<T> target,
                             long work, long wireBytes, long conversionPeakBytes) {}

    public record PredictedMotion(Vec3 position, Vec3 velocity, double anticipation) {}
    public record Interception(Vec3 position, double duration) {}
    public record LocalPose(Vec3 offset, Vec3 forward, Vec3 upHint) {}
    public record Pose(Target translation, FacingObservation attitude) {}
    public record TrailSample(Vec3 position, double time) {}
    public record Trail(List<TrailSample> samples, Revision frame, Revision observation, double advanceSpeed) {}
    public record TrailSettings(double distanceBehind, double maximumAge, double maximumSegmentLength) {}
    public enum RegionRelation { INSIDE, OUTSIDE }
    public record Region(Vec3 position, RegionRelation relation, List<Vec3> candidates,
                         Epoch epoch, Revision observation) {}
    public record Destinations(List<Vec3> points, Epoch epoch, Revision observation) {}
    public record WanderSettings(double speed, double maximumTurn) {}
    public record RandomPoint(long index, Target observation) {}

    /** Zero means unassigned in the assignment table. The offset is frame-local. */
    public record FormationSlot(long identity, Vec3 offset) {}

    /** Borrowed assignments in snapshot actor order, stable for the duration of an invocation. */
    public record FormationAssignments(Revision formation, Revision population, List<FormationSlot> slots) {}

    /** One host assignment at the requested index, with the size of its full table. */
    public record FormationMemberAssignment(Revision formation, Revision population, int count, FormationSlot slot) {}

    /** Snapshot-local actor indices in strictly increasing order, borrowed for one call. */
    public record FormationRoster(Revision formation, Revision population, List<Integer> indices) {}

    public record FormationFrame(Frame frame, Epoch epoch, Revision formation) {}

    public record FormationPlacement(long slot, Target observation, Epoch epoch, Revision formation,
                                     Revision population, Revision world, long body, long observationVersion) {
        /** Check freshness under the host's serialized assignment publication. */
        public boolean matches(Epoch currentEpoch, Revision currentFormation, Revision currentPopulation,
                               Observation observed) {
            return epoch.frame().equals(currentEpoch.frame()) && epoch.time() == currentEpoch.time()
                && formation.equals(currentFormation)
                && population.equals(currentPopulation) && world.equals(observed.source())
                && body == observed.body() && observationVersion == observed.version()
                && epoch.time() == observed.time();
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
        return resolve(limits.maximumWireBytes(), wire -> {
            var output = RgnSteeringLeadReport.allocate(wire);
            int status = RgnNative.rgnSteeringPredictLead(wire.target(target), wire.epoch(epoch),
                wire.lead(lead), wire.predictionSettings(settings), limits.work(), output);
            return outcome(status, RgnSteeringLeadReport.diagnostics(output), wire,
                () -> new PredictedMotion(GroundWire.point(RgnSteeringLeadReport.position(output)),
                    GroundWire.point(RgnSteeringLeadReport.velocity(output)), RgnSteeringLeadReport.anticipation(output)));
        });
    }

    /** A null epoch is allowed for a static target. */
    public Outcome<Interception> intercept(Vec3 observer, Target target, Epoch epoch,
                                           double maximumSpeed, double horizon, FixedLimits limits) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var output = RgnSteeringInterceptionReport.allocate(wire);
            int status = RgnNative.rgnSteeringPredictInterception(wire.vector(observer), wire.target(target),
                epoch == null ? MemorySegment.NULL : wire.epoch(epoch), maximumSpeed, horizon, limits.work(), output);
            return outcome(status, RgnSteeringInterceptionReport.diagnostics(output), wire,
                () -> new Interception(GroundWire.point(RgnSteeringInterceptionReport.position(output)),
                    RgnSteeringInterceptionReport.duration(output)));
        });
    }

    public Outcome<Target> offset(Frame frame, Vec3 localOffset, Epoch expected, FixedLimits limits) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var output = RgnSteeringTargetReport.allocate(wire);
            int status = RgnNative.rgnSteeringResolveOffset(wire.frame(frame), wire.vector(localOffset),
                wire.epoch(expected), limits.work(), output);
            return targetOutcome(status, output, wire);
        });
    }

    /** Resolve the sampled center and velocity. ABSENT means the roster is empty. */
    public Outcome<Target> formationCenter(AvoidanceSnapshot snapshot, FormationRoster roster, Epoch epoch,
            Revision expectedFormation, CollectionLimits limits) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var handle = snapshot.handle();
            var input = RgnFormationCenterInput.allocate(wire);
            SteeringWire.writeEpoch(RgnFormationCenterInput.epoch(input), epoch);
            GroundWire.write(RgnFormationCenterInput.formation(input), expectedFormation);
            GroundWire.write(RgnFormationCenterInput.rosterFormation(input), roster.formation());
            GroundWire.write(RgnFormationCenterInput.population(input), roster.population());
            writeLimits(RgnFormationCenterInput.limits(input), limits);
            var output = RgnSteeringTargetReport.allocate(wire);
            int count = roster.indices().size();
            var indices = collection(wire, limits, roster.indices(), count, ValueLayout.JAVA_LONG,
                Issue.TERM_LIMIT, (entry, index) -> entry.set(ValueLayout.JAVA_LONG, 0, index.longValue()));
            return targetOutcome(RgnNative.rgnSteeringResolveFormationCenter(handle, input, indices, count, output),
                output, wire);
        });
    }

    /** Propose a sampled free endpoint from candidates in strictly increasing unsigned identity order. */
    public Outcome<FormationPlacement> selectFormationSlot(AvoidanceSnapshot snapshot, FormationFrame frame,
            FormationAssignments assignments, int bodyIndex, Observation observed, List<FormationSlot> candidates,
            double clearance, CollectionLimits limits) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var handle = snapshot.handle();
            int assignmentCount = assignments.slots().size();
            int candidateCount = candidates.size();
            checkCollectionLimits((long) assignmentCount + candidateCount, limits, Issue.TERM_LIMIT);
            var input = formationInput(wire, frame, assignments.formation(), assignments.population(), bodyIndex, limits);
            var body = RgnObservation.allocate(wire);
            ExecutionWire.write(body, observed);
            var output = RgnFormationPlacementReport.allocate(wire);
            var table = formationSlots(wire, limits, assignments.slots(), assignmentCount);
            var choices = formationSlots(wire, limits, candidates, candidateCount);
            int status = RgnNative.rgnSteeringSelectFormationSlot(handle, input, body, table, assignmentCount,
                choices, candidateCount, clearance, output);
            return outcome(status, RgnFormationPlacementReport.diagnostics(output), wire,
                () -> new FormationPlacement(RgnFormationPlacementReport.slot(output),
                    readTarget(RgnFormationPlacementReport.target(output)),
                    SteeringWire.readEpoch(RgnFormationPlacementReport.epoch(output)),
                    GroundWire.revision(RgnFormationPlacementReport.formation(output)),
                    GroundWire.revision(RgnFormationPlacementReport.population(output)),
                    GroundWire.revision(RgnFormationPlacementReport.world(output)),
                    RgnFormationPlacementReport.body(output), RgnFormationPlacementReport.observationVersion(output)));
        });
    }

    /**
     * Resolve the published assignment to a target preference. ABSENT means unassigned.
     * Reads one list entry. Indexed access is constant for a random-access table.
     */
    public Outcome<Target> assignedFormationSlot(AvoidanceSnapshot snapshot, FormationFrame frame,
            FormationAssignments assignments, int bodyIndex, long body, CollectionLimits limits) {
        var slots = assignments.slots();
        return assignedFormationMember(snapshot, frame, assignments.formation(), assignments.population(), slots.size(),
            bodyIndex, body, limits, slots::get);
    }

    /** Resolve one entry already read by the host, without traversing an assignment list. */
    public Outcome<Target> assignedFormationMember(AvoidanceSnapshot snapshot, FormationFrame frame,
            FormationMemberAssignment assignment, int bodyIndex, long body, CollectionLimits limits) {
        return assignedFormationMember(snapshot, frame, assignment.formation(), assignment.population(),
            assignment.count(), bodyIndex, body, limits, index -> assignment.slot());
    }

    private Outcome<Target> assignedFormationMember(AvoidanceSnapshot snapshot, FormationFrame frame,
            Revision formation, Revision population, int count, int bodyIndex, long body, CollectionLimits limits,
            IntFunction<FormationSlot> readSlot) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var handle = snapshot.handle();
            if (bodyIndex < 0 || bodyIndex >= count) {
                throw new SteeringWire.Failure(Status.INVALID, Issue.INVALID_INPUT);
            }
            if (count > limits.maximumEntries()) {
                throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.TERM_LIMIT);
            }
            if (limits.work() == 0) {
                throw new SteeringWire.Failure(Status.WORK_LIMIT, Issue.NONE);
            }
            var input = formationInput(wire, frame, formation, population, bodyIndex, limits);
            var output = RgnSteeringTargetReport.allocate(wire);
            var slot = RgnFormationSlot.allocate(wire);
            writeFormationSlot(slot, readSlot.apply(bodyIndex));
            return targetOutcome(RgnNative.rgnSteeringResolveAssignedFormationMember(handle, input, body,
                slot, count, output), output, wire);
        });
    }

    private static MemorySegment formationInput(SteeringWire wire, FormationFrame frame,
            Revision assignmentFormation, Revision population, int bodyIndex, CollectionLimits limits) {
        var input = RgnFormationInput.allocate(wire);
        SteeringWire.writeFrame(RgnFormationInput.frame(input), frame.frame());
        SteeringWire.writeEpoch(RgnFormationInput.epoch(input), frame.epoch());
        GroundWire.write(RgnFormationInput.formation(input), frame.formation());
        GroundWire.write(RgnFormationInput.assignmentFormation(input), assignmentFormation);
        GroundWire.write(RgnFormationInput.population(input), population);
        RgnFormationInput.bodyIndex(input, bodyIndex);
        writeLimits(RgnFormationInput.limits(input), limits);
        return input;
    }

    private static MemorySegment formationSlots(SteeringWire wire, CollectionLimits limits,
            List<FormationSlot> slots, int count) {
        return collection(wire, limits, slots, count, RgnFormationSlot.layout(), Issue.TERM_LIMIT,
            SteeringTargets::writeFormationSlot);
    }

    private static void writeFormationSlot(MemorySegment output, FormationSlot slot) {
        RgnFormationSlot.identity(output, slot.identity());
        GroundWire.write(RgnFormationSlot.offset(output), slot.offset());
    }

    public Outcome<Pose> pose(Frame frame, LocalPose local, Epoch expected, FixedLimits limits) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var input = RgnSteeringLocalPose.allocate(wire);
            GroundWire.write(RgnSteeringLocalPose.offset(input), local.offset());
            GroundWire.write(RgnSteeringLocalPose.forward(input), local.forward());
            GroundWire.write(RgnSteeringLocalPose.upHint(input), local.upHint());
            var output = RgnSteeringPoseReport.allocate(wire);
            int status = RgnNative.rgnSteeringResolvePose(wire.frame(frame), input,
                wire.epoch(expected), limits.work(), output);
            return outcome(status, RgnSteeringPoseReport.diagnostics(output), wire,
                () -> new Pose(readTarget(RgnSteeringPoseReport.translation(output)), new FacingObservation(
                    GroundWire.point(RgnSteeringPoseReport.forward(output)),
                    GroundWire.point(RgnSteeringPoseReport.angularVelocity(output)),
                    SteeringWire.readEpoch(RgnSteeringPoseReport.epoch(output)),
                    RgnSteeringPoseReport.hasUpHint(output) == 0 ? null
                        : GroundWire.point(RgnSteeringPoseReport.upHint(output)))));
        });
    }

    public Outcome<Target> trail(Trail trail, Epoch expected, TrailSettings settings, CollectionLimits limits) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var input = RgnSteeringTrailInput.allocate(wire);
            GroundWire.write(RgnSteeringTrailInput.frame(input), trail.frame());
            GroundWire.write(RgnSteeringTrailInput.observation(input), trail.observation());
            SteeringWire.writeEpoch(RgnSteeringTrailInput.expected(input), expected);
            RgnSteeringTrailInput.advanceSpeed(input, trail.advanceSpeed());
            RgnSteeringTrailInput.distanceBehind(input, settings.distanceBehind());
            RgnSteeringTrailInput.maximumAge(input, settings.maximumAge());
            RgnSteeringTrailInput.maximumSegmentLength(input, settings.maximumSegmentLength());
            writeLimits(RgnSteeringTrailInput.limits(input), limits);
            var output = RgnSteeringTargetReport.allocate(wire);
            int count = trail.samples().size();
            var samples = collection(wire, limits, trail.samples(), count, RgnSteeringTrailSample.layout(),
                Issue.TRAIL_SAMPLE_LIMIT, SteeringTargets::writeTrailSample);
            return targetOutcome(RgnNative.rgnSteeringResolveTrail(input, samples, count, output), output, wire);
        });
    }

    /** Inside observations ignore the candidate list. Outside observations borrow it for this call. */
    public Outcome<Target> region(Region region, Vec3 observedPosition, Epoch expected, CollectionLimits limits) {
        return resolve(limits.maximumWireBytes(), wire -> {
            var input = RgnSteeringRegionInput.allocate(wire);
            GroundWire.write(RgnSteeringRegionInput.position(input), region.position());
            GroundWire.write(RgnSteeringRegionInput.observedPosition(input), observedPosition);
            GroundWire.write(RgnSteeringRegionInput.observation(input), region.observation());
            SteeringWire.writeEpoch(RgnSteeringRegionInput.epoch(input), region.epoch());
            SteeringWire.writeEpoch(RgnSteeringRegionInput.expected(input), expected);
            RgnSteeringRegionInput.relation(input, switch (region.relation()) {
                case INSIDE -> RgnNative.rgnSteeringRegionInside();
                case OUTSIDE -> RgnNative.rgnSteeringRegionOutside();
            });
            writeLimits(RgnSteeringRegionInput.limits(input), limits);
            var output = RgnSteeringTargetReport.allocate(wire);
            int count = region.relation() == RegionRelation.INSIDE ? 0 : region.candidates().size();
            var points = count == 0 ? MemorySegment.NULL : collection(wire, limits, region.candidates(),
                count, RgnVec3.layout(), Issue.TERM_LIMIT, GroundWire::write);
            return targetOutcome(RgnNative.rgnSteeringResolveRegion(input, points, count, output), output, wire);
        });
    }

    public Exploration<Direction> wander(Vec3 heading, Vec3 planeNormal, WanderSettings settings,
                                         Sample sample, FixedLimits limits) {
        return withWire(limits.maximumWireBytes(), wire -> {
            var input = RgnSteeringWanderInput.allocate(wire);
            GroundWire.write(RgnSteeringWanderInput.previousHeading(input), heading);
            RgnSteeringWanderInput.planeNormal(input, planeNormal == null ? MemorySegment.NULL : wire.vector(planeNormal));
            RgnSteeringWanderInput.speed(input, settings.speed());
            RgnSteeringWanderInput.maximumTurn(input, settings.maximumTurn());
            RgnSteeringWanderInput.work(input, limits.work());
            writeSample(RgnSteeringWanderInput.sample(input), sample);
            var output = RgnSteeringWanderReport.allocate(wire);
            int status = RgnNative.rgnSteeringProposeWander(input, output);
            var result = outcome(status, RgnSteeringWanderReport.diagnostics(output), wire, () -> {
                var target = RgnSteeringWanderReport.target(output);
                return new Direction(GroundWire.point(RgnSteeringDirection.direction(target)),
                    RgnSteeringDirection.speed(target));
            });
            return new Exploration<>(result, RgnSteeringWanderReport.nextOffset(output));
        }, (failure, used) -> new Exploration<>(refusal(failure, used), sample.offset()));
    }

    public Exploration<RandomPoint> randomPoint(Destinations destinations, Epoch expected,
                                                Sample sample, CollectionLimits limits) {
        return withWire(limits.maximumWireBytes(), wire -> {
            var input = RgnSteeringDestinationInput.allocate(wire);
            GroundWire.write(RgnSteeringDestinationInput.observation(input), destinations.observation());
            SteeringWire.writeEpoch(RgnSteeringDestinationInput.epoch(input), destinations.epoch());
            SteeringWire.writeEpoch(RgnSteeringDestinationInput.expected(input), expected);
            writeSample(RgnSteeringDestinationInput.sample(input), sample);
            writeLimits(RgnSteeringDestinationInput.limits(input), limits);
            var output = RgnSteeringRandomPointReport.allocate(wire);
            int count = destinations.points().size();
            var points = collection(wire, limits, destinations.points(), count, RgnVec3.layout(),
                Issue.TERM_LIMIT, GroundWire::write);
            int status = RgnNative.rgnSteeringSelectRandomPoint(input, points, count, output);
            var result = outcome(status, RgnSteeringRandomPointReport.diagnostics(output), wire,
                () -> new RandomPoint(RgnSteeringRandomPointReport.index(output),
                    readTarget(RgnSteeringRandomPointReport.target(output))));
            return new Exploration<>(result, RgnSteeringRandomPointReport.nextOffset(output));
        }, (failure, used) -> new Exploration<>(refusal(failure, used), sample.offset()));
    }

    private static void writeSample(MemorySegment output, Sample sample) {
        RgnSteeringExplorationSample.seed(output, sample.seed());
        RgnSteeringExplorationSample.offset(output, sample.offset());
    }

    private static void writeLimits(MemorySegment output, CollectionLimits limits) {
        RgnSteeringTargetLimits.maximumEntries(output, limits.maximumEntries());
        RgnSteeringTargetLimits.maximumConversionBytes(output, limits.maximumConversionBytes());
        RgnSteeringTargetLimits.work(output, limits.work());
    }

    private static void writeTrailSample(MemorySegment output, TrailSample sample) {
        GroundWire.write(RgnSteeringTrailSample.position(output), sample.position());
        RgnSteeringTrailSample.time(output, sample.time());
    }

    // N caller-owned records are copied once into O(N) requested arena bytes
    // after checking the count, arena quota and minimum native copy grant.
    // No Java collection is copied.
    private static <T> MemorySegment collection(SteeringWire wire, CollectionLimits limits,
                                                List<T> values, int count, MemoryLayout layout,
                                                Issue limitIssue, BiConsumer<MemorySegment, T> write) {
        checkCollectionLimits(count, limits, limitIssue);
        if (count == 0) {
            return MemorySegment.NULL;
        }
        long stride = layout.byteSize();
        var output = wire.allocate(Math.multiplyExact(count, stride), layout.byteAlignment());
        int index = 0;
        for (var value : values) {
            if (index >= count) {
                throw new SteeringWire.Failure(Status.INVALID, Issue.INVALID_INPUT);
            }
            write.accept(output.asSlice(index++ * stride, stride), value);
        }
        if (index != count) {
            throw new SteeringWire.Failure(Status.INVALID, Issue.INVALID_INPUT);
        }
        return output;
    }

    private static void checkCollectionLimits(long count, CollectionLimits limits, Issue limitIssue) {
        if (count > limits.maximumEntries()) {
            throw new SteeringWire.Failure(Status.MEMORY_LIMIT, limitIssue);
        }
        if (count > limits.work()) {
            throw new SteeringWire.Failure(Status.WORK_LIMIT, Issue.NONE);
        }
    }

    static Target readTarget(MemorySegment target) {
        var point = GroundWire.point(RgnSteeringOwnedTarget.position(target));
        if (RgnSteeringOwnedTarget.hasMotion(target) == 0) {
            return new Target(point, null);
        }
        var motion = RgnSteeringOwnedTarget.motion(target);
        var model = RgnSteeringTargetMotion.timeModel(motion) == RgnNative.rgnSteeringInstantaneousTarget()
            ? TimeModel.INSTANTANEOUS : TimeModel.LINEAR;
        return new Target(point, new TargetMotion(GroundWire.point(RgnSteeringTargetMotion.velocity(motion)),
            GroundWire.revision(RgnSteeringTargetMotion.frame(motion)),
            GroundWire.revision(RgnSteeringTargetMotion.observation(motion)),
            RgnSteeringTargetMotion.sampledAt(motion), RgnSteeringTargetMotion.validUntil(motion), model));
    }

    private static Outcome<Target> targetOutcome(int status, MemorySegment output, SteeringWire wire) {
        return outcome(status, RgnSteeringTargetReport.diagnostics(output), wire,
            () -> readTarget(RgnSteeringTargetReport.target(output)));
    }

    static <T> Outcome<T> outcome(int status, MemorySegment diagnostics, SteeringWire wire, Supplier<T> read) {
        return new Outcome<>(NativeStatus.decode(status),
            SteeringWire.issue(RgnSteeringTargetDiagnostics.issue(diagnostics)),
            RgnSteeringTargetDiagnostics.hasTarget(diagnostics) == 0 ? Optional.empty() : Optional.of(read.get()),
            RgnSteeringTargetDiagnostics.work(diagnostics), wire.used(),
            RgnSteeringTargetDiagnostics.conversionPeakBytes(diagnostics));
    }

    static <T> Outcome<T> resolve(long maximumWireBytes, Function<SteeringWire, Outcome<T>> operation) {
        return withWire(maximumWireBytes, operation, SteeringTargets::refusal);
    }

    private static <T> T withWire(long maximumWireBytes, Function<SteeringWire, T> operation,
                                  BiFunction<SteeringWire.Failure, Long, T> onFailure) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringWire(arena, maximumWireBytes, 0);
            try {
                return operation.apply(wire);
            } catch (SteeringWire.Failure failure) {
                return onFailure.apply(failure, wire.used());
            }
        }
    }

    private static <T> Outcome<T> refusal(SteeringWire.Failure failure, long used) {
        return new Outcome<>(failure.status, failure.issue, Optional.empty(), 0, used, 0);
    }
}
