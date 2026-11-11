// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.configuration;

import rgn.internal.transport.execution.RecoveryWire;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.EnumSet;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.Set;
import rgn.internal.ffm.RgnFollowingAvoidanceSettings;
import rgn.internal.ffm.RgnFollowingConfigurationReport;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationAvoidance;
import rgn.internal.ffm.RgnNavigationChecks;
import rgn.internal.ffm.RgnNavigationExecution;
import rgn.internal.ffm.RgnNavigationFollowingInfo;
import rgn.internal.ffm.RgnNavigationSectionInfo;
import rgn.internal.ffm.RgnNavigationSectionOrigins;
import rgn.internal.ffm.RgnNavigationSectionReport;
import rgn.internal.ffm.RgnNavigationSequence;
import rgn.internal.ffm.RgnNavigationSmoothingInfo;
import rgn.internal.ffm.RgnNavigationSteeringInfo;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringRangeSettings;
import rgn.internal.transport.steering.SteeringProgramWire;
import rgn.motion.steering.SteeringChoice;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.OrientedFollowing.FacingTarget;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.FacingSettings;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.RangeSettings;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.Axes;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Configuration;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.FollowingStatistics;
import rgn.navigation.configuration.NavigationSections.IncrementalResources;
import rgn.navigation.configuration.NavigationSections.Limits;
import rgn.navigation.configuration.NavigationSections.Origins;
import rgn.navigation.configuration.NavigationSections.Report;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.configuration.NavigationSections.Smoothing;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

public final class NavigationSectionReportWire {
    private NavigationSectionReportWire() {}
    private static Set<Section> sections(int mask) {
        var result = EnumSet.noneOf(Section.class);
        int known = 0;
        for (var section : Section.values()) {
            known |= NavigationSectionsWire.section(section);
            if ((mask & NavigationSectionsWire.section(section)) != 0)
                result.add(section);
        }
        if ((mask & ~known) != 0)
            throw new LinkageError("Unknown native navigation section bits: " + mask);
        return result;
    }
    private static Origins origins(MemorySegment input) {
        return new Origins(sections(RgnNavigationSectionOrigins.present(input)),
                           sections(RgnNavigationSectionOrigins.request(input)),
                           sections(RgnNavigationSectionOrigins.profile(input)));
    }
    private static final class ReportBudget implements SteeringProgramWire.InspectionBudget {
        final Limits limits;
        long used, work;
        ReportBudget(Limits limits) {
            this.limits = limits;
        }
        void charge(long bytes) {
            if (bytes < 0 || bytes > limits.maximumReportBytes() - used)
                throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.NONE);
            used += bytes;
        }
        @Override
        public void records(long count, long width) {
            if (count < 0 || width <= 0)
                throw new LinkageError("Invalid native report count");
            if (count > limits.maximumSteeringInspectionWork() - work)
                throw new SteeringWire.Failure(Status.WORK_LIMIT, Issue.NONE);
            if (count > (limits.maximumReportBytes() - used) / width)
                throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.NONE);
            work += count;
            charge(count * width);
        }
        @Override
        public String key(MemorySegment input) {
            long count = RgnSteeringKey.bytes(input);
            if (count < 0 || count > limits.movement().navigation().strategyKeyBytes() ||
                count > Integer.MAX_VALUE)
                throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.NONE);
            charge(count);
            if (count == 0)
                return "";
            var data = RgnSteeringKey.data(input);
            if (data.equals(MemorySegment.NULL))
                throw new LinkageError("Native key has bytes without data");
            return new String(data.reinterpret(count).toArray(JAVA_BYTE), StandardCharsets.UTF_8);
        }
    }
    public static Report report(MemorySegment profile, MemorySegment input,
                                MovementRequest.Report movement, Limits limits) {
        var budget = new ReportBudget(limits);
        boolean ready = movement.status() == Status.READY;
        // P passes, W weights and K UTF-8 key bytes: O(P+W+K) bounded copy.
        // The payload cap excludes fixed records, Java references/objects/VM and
        // native inspection controls. No native view escapes these calls.
        var configuration = ready ? Optional.of(configuration(profile, false, budget))
                                  : Optional.<Configuration>empty();
        var repair = ready && movement.navigation().orElseThrow().repair().isPresent()
                         ? Optional.of(configuration(profile, true, budget))
                         : Optional.<Configuration>empty();
        return new Report(movement, configuration, repair,
                          followingStatistics(RgnNavigationSectionReport.following(input)),
                          followingStatistics(RgnNavigationSectionReport.repairFollowing(input)),
                          RgnNavigationSectionReport.followingResidentBytes(input),
                          RgnNavigationSectionReport.followingPeakBytes(input), budget.used,
                          budget.work);
    }
    private static FollowingStatistics followingStatistics(MemorySegment input) {
        return new FollowingStatistics(RgnFollowingConfigurationReport.candidates(input),
                                       RgnFollowingConfigurationReport.residentBytes(input),
                                       RgnFollowingConfigurationReport.peakBytes(input),
                                       RgnFollowingConfigurationReport.quotaControlBytes(input),
                                       RgnFollowingConfigurationReport.sharedTable(input) != 0);
    }
    private static Configuration configuration(MemorySegment profile, boolean repair,
                                               ReportBudget budget) {
        try (var call = Arena.ofConfined()) {
            var input = RgnNavigationSectionInfo.allocate(call);
            var recipe = call.allocate(ADDRESS);
            var program = call.allocate(ADDRESS);
            var status =
                NativeStatus.decode(RgnNative.rgnNavigationProfileInspectSectionsWithChoice(
                    profile, repair ? 1 : 0, input, recipe, program));
            var recipeHandle = recipe.get(ADDRESS, 0);
            var programHandle = program.get(ADDRESS, 0);
            try {
                if (status != Status.READY)
                    throw new SteeringWire.Failure(status, Issue.NONE);
                var origin = origins(RgnNavigationSectionInfo.origins(input));
                var checks = RgnNavigationSectionInfo.checks(input);
                var sequence = RgnNavigationSectionInfo.sequence(input);
                var execution = RgnNavigationSectionInfo.execution(input);
                return new Configuration(
                    origin, budget.key(RgnNavigationSectionInfo.strategy(input)),
                    new Checks(RgnNavigationChecks.bytes(checks),
                               RgnNavigationChecks.positionError(checks),
                               RgnNavigationChecks.velocityError(checks)),
                    new Sequence(RgnNavigationSequence.phases(sequence),
                                 RgnNavigationSequence.scratchBytes(sequence),
                                 RgnNavigationSequence.bytes(sequence)),
                    new Execution(RgnNavigationExecution.positionError(execution),
                                  RgnNavigationExecution.velocityError(execution),
                                  RgnNavigationExecution.timeError(execution),
                                  RgnNavigationExecution.maximumStep(execution),
                                  RgnNavigationExecution.samplingBytes(execution),
                                  RgnNavigationExecution.hasRecovery(execution) == 0
                                      ? Optional.empty()
                                      : Optional.of(RecoveryWire.read(
                                            RgnNavigationExecution.recovery(execution)))),
                    origin.present().contains(Section.INCREMENTAL)
                        ? Optional.of(new IncrementalResources(
                              RgnNavigationSectionInfo.incrementalScratchBytes(input),
                              RgnNavigationSectionInfo.incrementalChangedStates(input)))
                        : Optional.empty(),
                    origin.present().contains(Section.STEERING)
                        ? Optional.of(steeringInfo(RgnNavigationSectionInfo.steering(input)))
                        : Optional.empty(),
                    origin.present().contains(Section.SMOOTHING)
                        ? Optional.of(smoothingInfo(
                              profile, repair, RgnNavigationSectionInfo.smoothing(input), budget))
                        : Optional.empty(),
                    origin.present().contains(Section.FOLLOWING)
                        ? Optional.of(
                              followingInfo(RgnNavigationSectionInfo.following(input), budget,
                                            followingProgram(profile, repair, call)))
                        : Optional.empty(),
                    origin.present().contains(Section.STEERING_AVOIDANCE)
                        ? Optional.of(
                              avoidanceInfo(RgnNavigationSectionInfo.steeringAvoidance(input)))
                        : Optional.empty(),
                    origin.present().contains(Section.STEERING_CHOICE)
                        ? Optional.of(
                              !programHandle.equals(MemorySegment.NULL)
                                  ? SteeringProgramWire.inspect(programHandle, call, budget)
                                  : new SteeringChoice.Recipe(SteeringProgramWire.readRecipe(
                                        RgnNavigationSectionInfo.steeringRecipe(input), budget)))
                        : Optional.empty());
            } finally {
                // Both outputs are independent native owners. Retire even on report refusal.
                if (!recipeHandle.equals(MemorySegment.NULL))
                    RgnNative.rgnSteeringRecipeDestroy(recipeHandle);
                if (!programHandle.equals(MemorySegment.NULL))
                    RgnNative.rgnSteeringProgramDestroy(programHandle);
            }
        }
    }
    private static OptionalDouble optional(int mask, int bit, double value) {
        return (mask & bit) != 0 ? OptionalDouble.of(value) : OptionalDouble.empty();
    }
    private static SteeringSettings steeringInfo(MemorySegment input) {
        int mask = RgnNavigationSteeringInfo.present(input);
        var range = RgnNavigationSteeringInfo.range(input);
        var facing = RgnNavigationSteeringInfo.facing(input);
        var settings = new Settings(
            RgnNavigationSteeringInfo.maximumSpeed(input),
            RgnNavigationSteeringInfo.maximumAcceleration(input),
            RgnNavigationSteeringInfo.arrivalRadius(input),
            RgnNavigationSteeringInfo.slowingRadius(input),
            optional(mask, RgnNative.rgnNavigationSteeringFlee(),
                     RgnNavigationSteeringInfo.fleeDistance(input)),
            (mask & RgnNative.rgnNavigationSteeringPrediction()) != 0
                ? new PredictionSettings(
                      RgnNavigationSteeringInfo.maximumPredictionTime(input),
                      optional(mask, RgnNative.rgnNavigationSteeringTargetAcceleration(),
                               RgnNavigationSteeringInfo.maximumTargetAcceleration(input)))
                : null,
            (mask & RgnNative.rgnNavigationSteeringRange()) != 0
                ? new RangeSettings(RgnSteeringRangeSettings.minimumDistance(range),
                                    RgnSteeringRangeSettings.preferredDistance(range),
                                    RgnSteeringRangeSettings.maximumDistance(range),
                                    RgnSteeringRangeSettings.responseTime(range))
                : null,
            optional(mask, RgnNative.rgnNavigationSteeringTangential(),
                     RgnNavigationSteeringInfo.tangentialSpeed(input)),
            (mask & RgnNative.rgnNavigationSteeringFacing()) != 0
                ? new FacingSettings(RgnSteeringFacingSettings.responseTime(facing),
                                     RgnSteeringFacingSettings.maximumSpeed(facing),
                                     RgnSteeringFacingSettings.maximumAcceleration(facing))
                : null);
        var composition = new CompositionSettings(
            optional(mask, RgnNative.rgnNavigationSteeringPlane(),
                     RgnNavigationSteeringInfo.planeResponseTime(input)),
            optional(mask, RgnNative.rgnNavigationSteeringRendezvous(),
                     RgnNavigationSteeringInfo.rendezvousResponseTime(input)));
        var spring = (mask & RgnNative.rgnNavigationSteeringSpring()) != 0
                         ? Optional.of(new SpringSettings(
                               RgnNavigationSteeringInfo.springStiffness(input),
                               RgnNavigationSteeringInfo.springDamping(input),
                               RgnNavigationSteeringInfo.springMaximumInterval(input),
                               optional(mask, RgnNative.rgnNavigationSteeringSpringDistance(),
                                        RgnNavigationSteeringInfo.springPreferredDistance(input))))
                         : Optional.<SpringSettings>empty();
        return new SteeringSettings(settings, RgnNavigationSteeringInfo.maximumTerms(input),
                                    RgnNavigationSteeringInfo.scratchBytes(input), composition,
                                    spring);
    }
    private static Smoothing smoothingInfo(MemorySegment profile, boolean repair,
                                           MemorySegment input, ReportBudget budget) {
        long count = RgnNavigationSmoothingInfo.strategyCount(input);
        if (count < 0 || count > budget.limits.maximumSmoothingPasses() ||
            count > Integer.MAX_VALUE)
            throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.NONE);
        var keys = new ArrayList<String>((int)count);
        try (var call = Arena.ofConfined()) {
            var key = RgnSteeringKey.allocate(call);
            for (int i = 0; i < count; ++i) {
                var status = NativeStatus.decode(
                    RgnNative.rgnNavigationProfileSmoothingKey(profile, repair ? 1 : 0, i, key));
                if (status != Status.READY)
                    throw new LinkageError("Native smoothing key inspection failed: " + status);
                keys.add(budget.key(key));
            }
        }
        var gradient = RgnNavigationSmoothingInfo.hasGradient(input) != 0
                           ? Optional.of(new PlanSmoothing.Gradient(
                                 RgnNavigationSmoothingInfo.gradientFidelity(input),
                                 RgnNavigationSmoothingInfo.gradientStep(input),
                                 RgnNavigationSmoothingInfo.maximumDisplacement(input),
                                 RgnNavigationSmoothingInfo.convergenceDistance(input),
                                 RgnNavigationSmoothingInfo.maximumGradientIterations(input)))
                           : Optional.<PlanSmoothing.Gradient>empty();
        var natural = RgnNavigationSmoothingInfo.hasNatural(input) != 0
                          ? Optional.of(new PlanSmoothing.Natural(
                                RgnNavigationSmoothingInfo.naturalMaximumDisplacement(input),
                                RgnNavigationSmoothingInfo.maximumAccelerationError(input)))
                          : Optional.<PlanSmoothing.Natural>empty();
        return new Smoothing(keys, RgnNavigationSmoothingInfo.maximumPasses(input),
                             RgnNavigationSmoothingInfo.maximumAttempts(input),
                             RgnNavigationSmoothingInfo.maximumSpan(input),
                             RgnNavigationSmoothingInfo.maximumModels(input),
                             RgnNavigationSmoothingInfo.maximumFixedJunctions(input),
                             RgnNavigationSmoothingInfo.scratchBytes(input),
                             RgnNavigationSmoothingInfo.outputBytes(input), gradient, natural);
    }
    private static boolean followingProgram(MemorySegment profile, boolean repair, Arena call) {
        var enabled = call.allocate(JAVA_INT);
        var status = NativeStatus.decode(
            RgnNative.rgnNavigationProfileFollowingProgram(profile, repair ? 1 : 0, enabled));
        if (status != Status.READY)
            throw new SteeringWire.Failure(status, Issue.NONE);
        return enabled.get(JAVA_INT, 0) != 0;
    }

    private static Following followingInfo(MemorySegment input, ReportBudget budget,
                                           boolean useSteeringProgram) {
        String strategy = budget.key(RgnNavigationFollowingInfo.strategy(input));
        long count = RgnNavigationFollowingInfo.weightCount(input);
        if (count < 0 || count > budget.limits.movement().navigation().followingCandidates() ||
            count > Integer.MAX_VALUE)
            throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Issue.NONE);
        budget.charge(Math.multiplyExact(count, JAVA_DOUBLE.byteSize()));
        var weights = new ArrayList<Double>((int)count);
        if (count != 0) {
            var pointer = RgnNavigationFollowingInfo.weights(input);
            if (pointer.equals(MemorySegment.NULL))
                throw new LinkageError("Native weights have a count without data");
            var data = pointer.reinterpret(count * JAVA_DOUBLE.byteSize());
            for (int i = 0; i < count; ++i)
                weights.add(data.getAtIndex(JAVA_DOUBLE, i));
        }
        int mask = RgnNavigationFollowingInfo.axesPresent(input);
        Optional<Axes> axes = Optional.empty();
        if ((mask & RgnNative.rgnNavigationFollowingAxes()) != 0) {
            String radial = budget.key(RgnNavigationFollowingInfo.radial(input));
            String tangential = budget.key(RgnNavigationFollowingInfo.tangential(input));
            int facing = RgnNavigationFollowingInfo.facingTarget(input);
            if (facing != RgnNative.rgnFollowingFaceTranslation() &&
                facing != RgnNative.rgnFollowingFaceIndependent())
                throw new LinkageError("Unknown native following facing target: " + facing);
            axes = Optional.of(new Axes(
                radial.isEmpty() ? Optional.empty() : Optional.of(radial),
                tangential.isEmpty() ? Optional.empty() : Optional.of(tangential),
                budget.key(RgnNavigationFollowingInfo.facing(input)),
                facing == RgnNative.rgnFollowingFaceIndependent() ? FacingTarget.INDEPENDENT
                                                                  : FacingTarget.TRANSLATION,
                (mask & RgnNative.rgnNavigationFollowingTangentNormal()) != 0
                    ? Optional.of(
                          GeometryWire.point(RgnNavigationFollowingInfo.tangentNormal(input)))
                    : Optional.empty(),
                (mask & RgnNative.rgnNavigationFollowingFacingNormal()) != 0
                    ? Optional.of(
                          GeometryWire.point(RgnNavigationFollowingInfo.facingNormal(input)))
                    : Optional.empty(),
                (mask & RgnNative.rgnNavigationFollowingReversalAxis()) != 0
                    ? Optional.of(
                          GeometryWire.point(RgnNavigationFollowingInfo.reversalAxis(input)))
                    : Optional.empty()));
        }
        return new Following(
            strategy.isEmpty() ? Optional.empty() : Optional.of(strategy), weights,
            RgnNavigationFollowingInfo.lookAheadDistance(input),
            RgnNavigationFollowingInfo.maximumPhaseCost(input),
            RgnNavigationFollowingInfo.maximumLookAheadPhases(input),
            RgnNavigationFollowingInfo.maximumModels(input),
            RgnNavigationFollowingInfo.maximumFixedJunctions(input),
            RgnNavigationFollowingInfo.maximumCandidates(input),
            RgnNavigationFollowingInfo.maximumKeyBytes(input),
            RgnNavigationFollowingInfo.scratchBytes(input),
            RgnNavigationFollowingInfo.policyBytes(input),
            RgnNavigationFollowingInfo.maximumRecoveryPhases(input), axes,
            RgnNavigationFollowingInfo.hasAvoidance(input) != 0
                ? Optional.of(avoidanceInfo(RgnNavigationFollowingInfo.avoidance(input)))
                : Optional.empty(), useSteeringProgram);
    }
    private static Avoidance avoidanceInfo(MemorySegment input) {
        var settings = RgnNavigationAvoidance.settings(input);
        return new Avoidance(GeometryWire.revision(RgnNavigationAvoidance.frame(input)),
                             new OrientedFollowing.Avoidance(
                                 RgnFollowingAvoidanceSettings.trackingError(settings),
                                 RgnFollowingAvoidanceSettings.maximumNeighbors(settings),
                                 RgnFollowingAvoidanceSettings.maximumSubdivision(settings)));
    }
}
