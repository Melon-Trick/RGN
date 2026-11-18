// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.EnumSet;
import java.util.Optional;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.profile.ProfileComposition;
import rgn.support.Status;

/** Typed value mapping and copied reports. Native resolution remains the sole policy owner. */
final class ProfileSections {
    private ProfileSections() {}
    static NativeProfile.Request input(NavigationRequest request, NavigationSections sections,
                                       Optional<MovementRequest> movements) {
        var strategy = sections.strategyKey()
                           .map(AlgorithmKey::of)
                           .or(() -> sections.strategy().map(AlgorithmKey::of));
        var settings =
            sections.repair()
                .map(v -> new NativeProfile.Repair(v.key(), v.scratchBytes(), v.changedStates()))
                .or(()
                        -> sections.incremental().map(
                            v
                            -> new NativeProfile.Repair(AlgorithmKey.of(v.strategy()),
                                                        v.scratchBytes(), v.changedStates())));
        if (settings.isPresent() && request.repairRevision().isEmpty())
            throw new PlanningException(new NavigationPlan.Report(Status.UNSUPPORTED, 0, 0, 0, 0),
                                        null);
        var overrides = new NativeProfile.Overrides(
            strategy, request.search(), sections.checks(), sections.sequence(),
            sections.execution(), request.pathBytes(), Optional.empty(), sections.steering(),
            sections.smoothing().map(SmoothingSelection::builtin), sections.following(),
            sections.steeringAvoidance(), sections.steeringChoice().map(NativeChoice::nativeValue),
            Optional.empty(), sections.routePreference(),
            sections.partialRoute().map(NativeProfile.PartialPolicy::of));
        return new NativeProfile.Request(
            overrides, request.revision(),
            request.repairRevision().map(v -> new NativeProfile.RepairRequest(v, settings)),
            Optional.empty(), false, movements);
    }
    private static PlanningException failure(Status status, MovementRequest.Report movement) {
        return new PlanningException(new NavigationPlan.Report(status, movement.work(), 0, 0, 0),
                                     null, movement);
    }
    private static final NavigationSections.FollowingStatistics ABSENT_FOLLOWING =
        new NavigationSections.FollowingStatistics(0, 0, 0, 0, false);

    static NavigationSections.Report report(NativeProfile.Build built,
                                            MovementRequest.Report movement,
                                            NavigationSections.Limits limits) {
        if (built.profile().isEmpty())
            return new NavigationSections.Report(movement, Optional.empty(), Optional.empty(),
                                                 ABSENT_FOLLOWING, ABSENT_FOLLOWING, 0, 0, 0, 0);
        var child = built.profile().orElseThrow();
        var plan = child.sectionsPlan(limits);
        if (plan.status() != Status.READY)
            throw failure(plan.status(), movement);
        var copy = new Copy(child, plan, limits, movement);
        var configuration = copy.configuration(false);
        var repair = movement.navigation().orElseThrow().repair().isPresent()
                         ? Optional.of(copy.configuration(true))
                         : Optional.<NativeProfile.Info>empty();
        var memory = built.report().statistics().tables();
        return new NavigationSections.Report(
            movement, Optional.of(copy.value(configuration, false)),
            repair.map(info -> copy.value(info, true)), configuration.followingStatistics(),
            repair.map(NativeProfile.Info::followingStatistics).orElse(ABSENT_FOLLOWING),
            memory.map(ProfileComposition.TableStatistics::followingResidentBytes).orElse(0L),
            memory.map(ProfileComposition.TableStatistics::followingPeakBytes).orElse(0L),
            plan.bytes(), plan.steeringWork());
    }
    private static final class Copy {
        private final NativeProfile child;
        private final NativeProfile.SectionsPlan plan;
        private final NavigationSections.Limits limits;
        private final MovementRequest.Report movement;
        private long valuesWork, steeringWork;
        Copy(NativeProfile child, NativeProfile.SectionsPlan plan, NavigationSections.Limits limits,
             MovementRequest.Report movement) {
            this.child = child;
            this.plan = plan;
            this.limits = limits;
            this.movement = movement;
        }
        NativeProfile.Info configuration(boolean repair) {
            var read = child.read(repair, new NativeProfile.InspectionLimits(
                                              plan.bytes(), limits.maximumSmoothingPasses(),
                                              limits.movement().navigation().followingCandidates(),
                                              plan.valuesWork() - valuesWork));
            if (read.status() != Status.READY)
                throw failure(read.status(), movement);
            valuesWork += read.work();
            return read.info().orElseThrow();
        }
        private Optional<SteeringChoice.Inspection> inspection(boolean repair,
                                                               NativeProfile.Info info) {
            if (info.values().steeringChoice().isEmpty())
                return Optional.empty();
            var read = child.choice(repair, NativeRegistry.choiceControls().peerBytes(),
                                    new NativeChoice.InspectionLimits(
                                        plan.bytes(), plan.steeringWork(), plan.steeringWork(),
                                        plan.steeringWork() - steeringWork));
            if (read.status() != Status.READY)
                throw failure(read.status(), movement);
            steeringWork += read.work();
            try (var captured = read.choice().orElseThrow()) {
                return Optional.of(
                    captured instanceof SteeringRecipe recipe
                        ? new SteeringChoice.Recipe(recipe.axes())
                        : new SteeringChoice.Program(((SteeringProgram)captured).snapshot()));
            }
        }
        NavigationSections.Configuration value(NativeProfile.Info info, boolean repair) {
            var choice = inspection(repair, info);
            var present = EnumSet.noneOf(Section.class);
            var requested = EnumSet.noneOf(Section.class);
            var profile = EnumSet.noneOf(Section.class);
            for (var origin : info.origins()) {
                present.add(origin.section());
                if (origin.origin() == Origin.REQUEST)
                    requested.add(origin.section());
                if (origin.origin() == Origin.PROFILE)
                    profile.add(origin.section());
            }
            var v = info.values();
            return new NavigationSections.Configuration(
                new NavigationSections.Origins(present, requested, profile), v.strategy(),
                v.checks(), v.sequence(), v.execution(), v.incremental(), v.steering(),
                v.smoothing(), v.following(), v.steeringAvoidance(), choice, v.routePreference(),
                v.partialRoute());
        }
    }
}
