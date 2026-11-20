// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.configuration;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.Set;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing.FacingTarget;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing.AdaptiveSettings;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringChoice;
import rgn.navigation.search.CorridorSelection;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.execution.NavigationRecovery;
import rgn.support.Revision;

/** Whole native request sections. Absence inherits; zero remains explicit. */
public record
    NavigationSections(Optional<SearchStrategy> strategy, Optional<Checks> checks,
                       Optional<Sequence> sequence, Optional<Execution> execution,
                       Optional<Incremental> incremental, Optional<SteeringSettings> steering,
                       Optional<PlanSmoothing.Settings> smoothing, Optional<Following> following,
                       Optional<Avoidance> steeringAvoidance,
                       Optional<SteeringChoice> steeringChoice, Optional<String> strategyKey,
                       Optional<Repair> repair, Optional<CorridorSelection> routePreference,
                       Optional<PartialRoutePolicy> partialRoute) {
    public NavigationSections(Optional<SearchStrategy> strategy, Optional<Checks> checks,
                              Optional<Sequence> sequence, Optional<Execution> execution,
                              Optional<Incremental> incremental, Optional<SteeringSettings> steering,
                              Optional<PlanSmoothing.Settings> smoothing, Optional<Following> following,
                              Optional<Avoidance> steeringAvoidance, Optional<SteeringChoice> steeringChoice,
                              Optional<String> strategyKey, Optional<Repair> repair,
                              Optional<CorridorSelection> routePreference) {
        this(strategy, checks, sequence, execution, incremental, steering, smoothing, following,
             steeringAvoidance, steeringChoice, strategyKey, repair, routePreference, Optional.empty());
    }
    public NavigationSections(Optional<SearchStrategy> strategy, Optional<Checks> checks,
                              Optional<Sequence> sequence, Optional<Execution> execution,
                              Optional<Incremental> incremental, Optional<SteeringSettings> steering,
                              Optional<PlanSmoothing.Settings> smoothing, Optional<Following> following,
                              Optional<Avoidance> steeringAvoidance, Optional<SteeringChoice> steeringChoice,
                              Optional<String> strategyKey, Optional<Repair> repair) {
        this(strategy, checks, sequence, execution, incremental, steering, smoothing, following,
             steeringAvoidance, steeringChoice, strategyKey, repair, Optional.empty());
    }
    /** Compatibility constructor for sections selecting only built-in strategies. */
    public NavigationSections(Optional<SearchStrategy> strategy, Optional<Checks> checks,
                              Optional<Sequence> sequence, Optional<Execution> execution,
                              Optional<Incremental> incremental,
                              Optional<SteeringSettings> steering,
                              Optional<PlanSmoothing.Settings> smoothing,
                              Optional<Following> following, Optional<Avoidance> steeringAvoidance,
                              Optional<SteeringChoice> steeringChoice) {
        this(strategy, checks, sequence, execution, incremental, steering, smoothing, following,
             steeringAvoidance, steeringChoice, Optional.empty());
    }
    /** Compatibility constructor predating extensible request repair. */
    public NavigationSections(Optional<SearchStrategy> strategy, Optional<Checks> checks,
                              Optional<Sequence> sequence, Optional<Execution> execution,
                              Optional<Incremental> incremental,
                              Optional<SteeringSettings> steering,
                              Optional<PlanSmoothing.Settings> smoothing,
                              Optional<Following> following, Optional<Avoidance> steeringAvoidance,
                              Optional<SteeringChoice> steeringChoice,
                              Optional<String> strategyKey) {
        this(strategy, checks, sequence, execution, incremental, steering, smoothing, following,
             steeringAvoidance, steeringChoice, strategyKey, Optional.empty());
    }
    public NavigationSections {
        Objects.requireNonNull(strategy);
        Objects.requireNonNull(checks);
        Objects.requireNonNull(sequence);
        Objects.requireNonNull(execution);
        Objects.requireNonNull(incremental);
        Objects.requireNonNull(steering);
        Objects.requireNonNull(smoothing);
        Objects.requireNonNull(following);
        Objects.requireNonNull(steeringAvoidance);
        Objects.requireNonNull(steeringChoice);
        Objects.requireNonNull(strategyKey);
        Objects.requireNonNull(repair);
        Objects.requireNonNull(routePreference);
        Objects.requireNonNull(partialRoute);
        if (incremental.isPresent() && repair.isPresent())
            throw new IllegalArgumentException("Select either legacy incremental or repair key");
        if (strategy.isPresent() && strategyKey.isPresent())
            throw new IllegalArgumentException(
                "Select either a built-in strategy or a strategy key");
    }

    /** Closed section permissions, granted only by the root profile's owner. */
    public enum Section {
        STRATEGY,
        SEARCH,
        CHECKS,
        SEQUENCE,
        EXECUTION,
        PATH,
        INCREMENTAL,
        STEERING,
        SMOOTHING,
        FOLLOWING,
        STEERING_AVOIDANCE,
        STEERING_CHOICE,
        ROUTE_PREFERENCE,
        PARTIAL_ROUTE
    }

    public record Policy(Set<Section> allowed) {
        public Policy { allowed = Set.copyOf(allowed); }
        public static Policy allow(Section... values) { return new Policy(Set.of(values)); }
    }
    public record Checks(long bytes, double positionError, double velocityError) {
        public Checks { requireNonnegative(bytes); }
    }
    public record Sequence(long phases, long scratchBytes, long bytes) {
        public Sequence { requireNonnegative(phases, scratchBytes, bytes); }
    }
    public record
        Execution(double positionError, double velocityError, double timeError, double maximumStep,
                  long samplingBytes, Optional<NavigationRecovery> recovery) {
        public Execution(double positionError, double velocityError, double timeError,
                         double maximumStep, long samplingBytes) {
            this(positionError, velocityError, timeError, maximumStep, samplingBytes,
                 Optional.empty());
        }
        public Execution {
            requireNonnegative(samplingBytes);
            Objects.requireNonNull(recovery);
        }
    }
    public record Incremental(IncrementalStrategy strategy, long scratchBytes, long changedStates) {
        public Incremental {
            Objects.requireNonNull(strategy);
            requireNonnegative(scratchBytes, changedStates);
        }
    }
    /** Request-only atomic override. Revision comes from NavigationRequest.repairRevision. */
    public record Repair(String key, long scratchBytes, long changedStates) {
        public Repair {
            Objects.requireNonNull(key);
            requireNonnegative(scratchBytes, changedStates);
        }
    }
    /** Translation/angular settings and resource limits; no observation or actuation. */
    public record
        SteeringSettings(Settings settings, long maximumTerms, long scratchBytes,
                         CompositionSettings composition, Optional<SpringSettings> spring) {
        public SteeringSettings {
            Objects.requireNonNull(settings);
            Objects.requireNonNull(composition);
            Objects.requireNonNull(spring);
            requireNonnegative(maximumTerms, scratchBytes);
        }
    }
    public record Avoidance(Revision frame, OrientedFollowing.Avoidance settings) {
        public Avoidance {
            Objects.requireNonNull(frame);
            Objects.requireNonNull(settings);
        }
    }
    /** Orientation axes and optional required world frame. Steering parameters have their own section. */
    public record
        Axes(Optional<String> radial, Optional<String> tangential, String facing,
             FacingTarget facingTarget, Optional<Vec3> tangentNormal, Optional<Vec3> facingNormal,
             Optional<Vec3> reversalAxis, Optional<Revision> frame) {
        public Axes(Optional<String> radial, Optional<String> tangential, String facing,
                    FacingTarget facingTarget, Optional<Vec3> tangentNormal,
                    Optional<Vec3> facingNormal, Optional<Vec3> reversalAxis) {
            this(radial, tangential, facing, facingTarget, tangentNormal, facingNormal,
                 reversalAxis, Optional.empty());
        }

        public Axes {
            Objects.requireNonNull(radial);
            Objects.requireNonNull(tangential);
            Objects.requireNonNull(facing);
            Objects.requireNonNull(facingTarget);
            Objects.requireNonNull(tangentNormal);
            Objects.requireNonNull(facingNormal);
            Objects.requireNonNull(reversalAxis);
            Objects.requireNonNull(frame);
        }
    }
    public record
        Following(Optional<String> strategy, List<Double> weights, double lookAheadDistance,
                  double maximumPhaseCost, long maximumLookAheadPhases, long maximumModels,
                  long maximumFixedJunctions, long maximumCandidates, long maximumKeyBytes,
                  long scratchBytes, long policyBytes, long maximumRecoveryPhases,
                  Optional<Axes> axes, Optional<Avoidance> avoidance, boolean useSteeringProgram,
                  Optional<AdaptiveSettings> adaptive) {
        public Following(Optional<String> strategy, List<Double> weights, double lookAheadDistance,
                         double maximumPhaseCost, long maximumLookAheadPhases, long maximumModels,
                         long maximumFixedJunctions, long maximumCandidates, long maximumKeyBytes,
                         long scratchBytes, long policyBytes, long maximumRecoveryPhases,
                         Optional<Axes> axes, Optional<Avoidance> avoidance,
                         boolean useSteeringProgram) {
            this(strategy,
                 weights,
                 lookAheadDistance,
                 maximumPhaseCost,
                 maximumLookAheadPhases,
                 maximumModels,
                 maximumFixedJunctions,
                 maximumCandidates,
                 maximumKeyBytes,
                 scratchBytes,
                 policyBytes,
                 maximumRecoveryPhases,
                 axes,
                 avoidance,
                 useSteeringProgram,
                 Optional.empty());
        }
        public Following(Optional<String> strategy, List<Double> weights, double lookAheadDistance,
                         double maximumPhaseCost, long maximumLookAheadPhases, long maximumModels,
                         long maximumFixedJunctions, long maximumCandidates, long maximumKeyBytes,
                         long scratchBytes, long policyBytes, long maximumRecoveryPhases,
                         Optional<Axes> axes, Optional<Avoidance> avoidance) {
            this(strategy, weights, lookAheadDistance, maximumPhaseCost, maximumLookAheadPhases,
                 maximumModels, maximumFixedJunctions, maximumCandidates, maximumKeyBytes,
                 scratchBytes, policyBytes, maximumRecoveryPhases, axes, avoidance, false);
        }
        public Following {
            Objects.requireNonNull(strategy);
            weights = List.copyOf(weights);
            Objects.requireNonNull(axes);
            Objects.requireNonNull(avoidance);
            Objects.requireNonNull(adaptive);
            requireNonnegative(maximumLookAheadPhases, maximumModels, maximumFixedJunctions,
                               maximumCandidates, maximumKeyBytes, scratchBytes, policyBytes,
                               maximumRecoveryPhases);
        }
    }
    /** Wire input, native conversion/movement tables, following tables and report payload
     * have separate caps. Report bytes count UTF-8 keys, doubles and inspected program descriptors across both snapshots.
     * Descriptor widths belong to the active binding, not Java object sizes. JNI inspection work counts
     * native choice/key/node reads plus value assembly, separately from resolution.
     * Fixed controls, Java object/VM storage, inherited tables and host memory are separate. */
    public record
        Limits(MovementRequest.Limits movement, long followingBytes, long maximumSmoothingPasses,
               long maximumReportBytes, long maximumSteeringInspectionWork) {
        public Limits {
            Objects.requireNonNull(movement);
            requireNonnegative(followingBytes, maximumSmoothingPasses, maximumReportBytes,
                               maximumSteeringInspectionWork);
        }
    }
    /** Native layer provenance. The repair strategy/resources pass through a
     * request layer internally even when the external request inherits them. */
    public record Origins(Set<Section> present, Set<Section> request, Set<Section> profile) {
        public Origins {
            present = Set.copyOf(present);
            request = Set.copyOf(request);
            profile = Set.copyOf(profile);
        }
    }
    public record IncrementalResources(long scratchBytes, long changedStates) {}
    /** Native retained settings omit the input-only smoothing conversion byte cap. */
    public record
        Configuration(Origins origins, String strategy, Checks checks, Sequence sequence,
                      Execution execution, Optional<IncrementalResources> incremental,
                      Optional<SteeringSettings> steering,
                      Optional<PlanSmoothing.Configuration> smoothing,
                      Optional<Following> following, Optional<Avoidance> steeringAvoidance,
                      Optional<SteeringChoice.Inspection> steeringChoice,
                      Optional<CorridorSelection> routePreference,
                      Optional<PartialRoutePolicy.Selection> partialRoute) {
        public Configuration(Origins origins, String strategy, Checks checks, Sequence sequence,
                             Execution execution, Optional<IncrementalResources> incremental,
                             Optional<SteeringSettings> steering,
                             Optional<PlanSmoothing.Configuration> smoothing,
                             Optional<Following> following, Optional<Avoidance> steeringAvoidance,
                             Optional<SteeringChoice.Inspection> steeringChoice,
                             Optional<CorridorSelection> routePreference) {
            this(origins, strategy, checks, sequence, execution, incremental, steering, smoothing,
                 following, steeringAvoidance, steeringChoice, routePreference, Optional.empty());
        }
        public Configuration(Origins origins, String strategy, Checks checks, Sequence sequence,
                             Execution execution, Optional<IncrementalResources> incremental,
                             Optional<SteeringSettings> steering,
                             Optional<PlanSmoothing.Configuration> smoothing,
                             Optional<Following> following, Optional<Avoidance> steeringAvoidance,
                             Optional<SteeringChoice.Inspection> steeringChoice) {
            this(origins, strategy, checks, sequence, execution, incremental, steering, smoothing,
                 following, steeringAvoidance, steeringChoice, Optional.empty());
        }
    }
    public record FollowingStatistics(long candidates, long residentBytes, long peakBytes,
                                      long quotaControlBytes, boolean sharedTable) {}
    /** Successful snapshots own all Java values. Failed resolutions have no partial configuration. */
    public record
        Report(MovementRequest.Report movement, Optional<Configuration> configuration,
               Optional<Configuration> repair, FollowingStatistics following,
               FollowingStatistics repairFollowing, long followingResidentBytes,
               long followingPeakBytes, long copiedReportBytes, long steeringInspectionWork) {}

    public static Builder builder() { return new Builder(); }
    public static final class Builder {
        private Optional<SearchStrategy> strategy = Optional.empty();
        private Optional<String> strategyKey = Optional.empty();
        private Optional<Checks> checks = Optional.empty();
        private Optional<Sequence> sequence = Optional.empty();
        private Optional<Execution> execution = Optional.empty();
        private Optional<Incremental> incremental = Optional.empty();
        private Optional<Repair> repair = Optional.empty();
        private Optional<SteeringSettings> steering = Optional.empty();
        private Optional<PlanSmoothing.Settings> smoothing = Optional.empty();
        private Optional<Following> following = Optional.empty();
        private Optional<Avoidance> steeringAvoidance = Optional.empty();
        private Optional<SteeringChoice> steeringChoice = Optional.empty();
        private Optional<CorridorSelection> routePreference = Optional.empty();
        private Optional<PartialRoutePolicy> partialRoute = Optional.empty();
        private Builder() {}
        public Builder strategy(SearchStrategy value) {
            strategy = Optional.of(Objects.requireNonNull(value));
            strategyKey = Optional.empty();
            return this;
        }
        /** Extensible native registry key; permission and key quotas are resolved natively. */
        public Builder strategy(String value) {
            strategyKey = Optional.of(Objects.requireNonNull(value));
            strategy = Optional.empty();
            return this;
        }
        public Builder checks(Checks value) {
            checks = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder sequence(Sequence value) {
            sequence = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder execution(Execution value) {
            execution = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder incremental(Incremental value) {
            incremental = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder repair(Repair value) {
            repair = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder steering(SteeringSettings value) {
            steering = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder smoothing(PlanSmoothing.Settings value) {
            smoothing = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder following(Following value) {
            following = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder steeringAvoidance(Avoidance value) {
            steeringAvoidance = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        /** The native capability stays open through resolution, then its keys are shared. */
        public Builder steeringRecipe(SteeringRecipe value) { return steeringChoice(value); }
        public Builder steeringProgram(SteeringProgram value) { return steeringChoice(value); }
        public Builder steeringChoice(SteeringChoice value) {
            steeringChoice = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder preference(CorridorSelection value) {
            routePreference = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public Builder partialRoute(PartialRoutePolicy value) {
            partialRoute = Optional.of(Objects.requireNonNull(value));
            return this;
        }
        public NavigationSections build() {
            return new NavigationSections(strategy, checks, sequence, execution, incremental,
                                          steering, smoothing, following, steeringAvoidance,
                                          steeringChoice, strategyKey, repair, routePreference,
                                          partialRoute);
        }
    }
    private static void requireNonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Navigation section quotas must be nonnegative");
    }
}
