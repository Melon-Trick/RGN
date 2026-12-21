// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.Set;

import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.PathFollowing;
import rgn.motion.steering.Steering;
import rgn.internal.jni.movement.MovementValues;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.support.Revision;
import rgn.support.Status;

/** Assemble typed input declarations. All profile/subchain resolution stays C++. */
final class ProfileAssembly {
    private ProfileAssembly() {}
    private static final NativeProfile.Policy INTERNAL = new NativeProfile.Policy(
        true, true, true, true, true, true, true, true, true, true, true, true, true, true);
    private static NativeProfile.Policy external(BoundProfileBuilder builder) {
        Set<Section> allowed = builder.sectionRequestPolicy == null
                                   ? Set.of()
                                   : builder.sectionRequestPolicy.allowed();
        boolean legacy = builder.sectionRequestPolicy == null;
        return new NativeProfile.Policy(
            allowed.contains(Section.STRATEGY),
            legacy ? builder.requestPolicy.search() : allowed.contains(Section.SEARCH),
            allowed.contains(Section.CHECKS), allowed.contains(Section.SEQUENCE),
            allowed.contains(Section.EXECUTION),
            legacy ? builder.requestPolicy.path() : allowed.contains(Section.PATH),
            allowed.contains(Section.INCREMENTAL), allowed.contains(Section.STEERING),
            allowed.contains(Section.SMOOTHING), allowed.contains(Section.FOLLOWING),
            allowed.contains(Section.STEERING_AVOIDANCE),
            allowed.contains(Section.STEERING_CHOICE),
            allowed.contains(Section.ROUTE_PREFERENCE), allowed.contains(Section.PARTIAL_ROUTE));
    }
    private static Optional<AlgorithmKey> strategy(NavigationSections sections) {
        return sections.strategyKey()
            .map(AlgorithmKey::of)
            .or(() -> sections.strategy().map(AlgorithmKey::of));
    }
    private static NativeProfile.Overrides sections(NavigationSections value, NativeChoice choice) {
        if (value == null)
            return NativeProfile.Overrides.none();
        if (value.repair().isPresent() ||
            (value.incremental().isPresent() && strategy(value).isPresent()))
            throw ProfileInputs.failed(Status.INVALID);
        var selected =
            value.incremental().map(v -> AlgorithmKey.of(v.strategy())).or(() -> strategy(value));
        return new NativeProfile.Overrides(
            selected, Optional.empty(), value.checks(), value.sequence(), value.execution(),
            OptionalLong.empty(),
            value.incremental().map(v
                                    -> new NavigationSections.IncrementalResources(
                                        v.scratchBytes(), v.changedStates())),
            value.steering(), value.smoothing().map(SmoothingSelection::builtin), value.following(),
            value.steeringAvoidance(), Optional.ofNullable(choice), Optional.empty(),
            value.routePreference(), value.partialRoute().map(NativeProfile.PartialPolicy::of));
    }
    static NavigationSections.Following
    following(PathFollowing.Settings value, OrientedFollowing.Policy oriented, long maximumWire) {
        var limits = value.limits();
        var axes = oriented == null ? null : oriented.axes();
        var nativeAxes =
            axes == null
                ? Optional.<NavigationSections.Axes>empty()
                : Optional.of(new NavigationSections.Axes(
                      Optional.ofNullable(axes.radial()), Optional.ofNullable(axes.tangential()),
                      axes.facing(), axes.facingTarget(), Optional.ofNullable(axes.tangentNormal()),
                      Optional.ofNullable(axes.facingNormal()),
                      Optional.ofNullable(axes.reversalAxis()), Optional.of(oriented.frame())));
        var avoidance = oriented == null || oriented.avoidance() == null
                            ? Optional.<NavigationSections.Avoidance>empty()
                            : Optional.of(new NavigationSections.Avoidance(oriented.frame(),
                                                                           oriented.avoidance()));
        var weights = BoundProfileBuilder.capture(
            value.weights(),
            Math.min(limits.maximumCandidates(),
                     Math.min(limits.maximumWireBytes(), maximumWire) / Double.BYTES));
        return new NavigationSections.Following(Optional.ofNullable(value.strategy()),
                                                weights,
                                                value.lookAheadDistance(),
                                                value.maximumPhaseCost(),
                                                limits.maximumLookAheadPhases(),
                                                limits.maximumModels(),
                                                limits.maximumFixedJunctions(),
                                                limits.maximumCandidates(),
                                                limits.maximumKeyBytes(),
                                                limits.maximumScratchBytes(),
                                                limits.maximumPolicyBytes(),
                                                limits.maximumRecoveryPhases(),
                                                nativeAxes,
                                                avoidance,
                                                false,
                                                value.adaptive());
    }
    static NavigationSections.SteeringSettings steering(PathFollowing.Settings following,
                                                        OrientedFollowing.Policy oriented) {
        var value = following.velocity();
        var axes = oriented == null ? null : oriented.axes();
        var settings = new Steering.Settings(
            value.maximumSpeed(), value.maximumAcceleration(), value.arrivalRadius(),
            value.slowingRadius(), value.fleeDistance(), axes == null ? null : axes.prediction(),
            axes == null ? null : axes.range(),
            axes == null ? OptionalDouble.empty() : axes.tangentialSpeed(),
            axes == null ? null : axes.angular());
        return new NavigationSections.SteeringSettings(
            settings, value.maximumTerms(), value.maximumScratchBytes(),
            new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()),
            Optional.empty());
    }
    private static NativeProfile.Settings common(BoundProfileBuilder builder, long maximumWire) {
        var execution = builder.execution;
        var limits = builder.limits;
        var declared = builder.composition == null ? null : builder.composition.common();
        var baseFollowing =
            builder.orientation == null ? builder.following : builder.orientation.following();
        var following =
            baseFollowing == null || (declared != null && declared.following().isPresent())
                ? Optional.<NavigationSections.Following>empty()
                : Optional.of(following(baseFollowing, builder.orientation, maximumWire));
        var steering =
            baseFollowing == null || (declared != null && declared.steering().isPresent())
                ? Optional.<NavigationSections.SteeringSettings>empty()
                : Optional.of(steering(baseFollowing, builder.orientation));
        var smoothing =
            builder.smoothing == null || (declared != null && declared.smoothing().isPresent())
                ? Optional.<SmoothingSelection>empty()
                : Optional.of(SmoothingSelection.builtin(builder.smoothing));
        var domains =
            builder.composition == null ? null : builder.composition.commonRoutingDomains();
        return new NativeProfile.Settings(
            AlgorithmKey.of(builder.strategy),
            new NavigationRequest.Search(limits.searchStates(), limits.queueEntries(),
                                         limits.searchBytes()),
            new NavigationSections.Checks(limits.checkBytes(), execution.positionError(),
                                          execution.velocityError()),
            new NavigationSections.Sequence(limits.sequencePhases(), limits.sequenceScratchBytes(),
                                            limits.sequenceBytes()),
            new NavigationSections.Execution(execution.positionError(), execution.velocityError(),
                                             execution.timeError(), execution.maximumStep(),
                                             limits.samplingBytes()),
            limits.pathBytes(), Optional.empty(), steering, smoothing, following, Optional.empty(),
            Optional.empty(), domains == null ? NativeProfile.Domains.GROUND_AND_VOLUME : domains);
    }
    private static NativeProfile.RepairSelection repair(BoundProfileBuilder builder) {
        var explicit = builder.profileRepair;
        var chain = builder.composition == null ? null : builder.composition.repairSelection();
        if ((explicit != null && (chain != null || builder.repair != null)) ||
            (chain != null && builder.repair != null))
            throw ProfileInputs.failed(Status.INVALID);
        if (explicit != null)
            return explicit;
        if (chain != null)
            return chain;
        var value = builder.repair;
        return value == null
            ? null
            : new NativeProfile.RepairSelection(AlgorithmKey.of(value.strategy()),
                                                value.searchScratchBytes(), value.changedStates(),
                                                value.revision());
    }
    private static List<MovementCatalogue.Entry> entries(BoundProfileBuilder builder) {
        var result = new ArrayList<MovementCatalogue.Entry>(builder.catalogue.size());
        for (var value : builder.catalogue) {
            MovementCatalogue.Definition definition;
            double distance, duration;
            if (value instanceof NavigationProfile.HostedMove hosted) {
                definition =
                    new MovementCatalogue.Hosted(hosted.model().info().model(), hosted.model());
                distance = hosted.generationDistance();
                duration = hosted.duration();
            } else {
                var named = (NavigationProfile.NamedMove)value;
                var movement = named.movement();
                definition = new MovementCatalogue.Declared(
                    movement.model(),
                    MovementValues.description(movement, named.maximumControlAcceleration(),
                                               named.poseFromWorld(), named.gravityTransfer()));
                distance = movement.generationDistance();
                duration = movement.duration();
            }
            result.add(new MovementCatalogue.Entry(
                value.key(), definition,
                new MovementCatalogue.Generation(distance, List.of(duration))));
        }
        return result;
    }
    static NavigationProfile resolve(BoundProfileBuilder builder, Revision profile,
                                     Revision catalogue, NavigationProfile.SetupLimits setup,
                                     boolean sourceManaged) {
        if (NativeRawQuery.ownerCallActive())
            throw ProfileInputs.failed(Status.REENTRANT);
        ProfileSetup.preflight(builder, setup);
        var composition = builder.composition;
        if (!sourceManaged && builder.movementSelection != null &&
            !builder.movementSelection.catalogueRevision().equals(catalogue))
            throw ProfileInputs.failed(Status.STALE);
        var revisions = composition == null
                            ? new ProfileComposition.Revisions(profile, profile, profile)
                            : composition.settings.revisions();
        var input = new NativeProfile.Input(
            common(builder, composition == null ? setup.inputBytes()
                                                : composition.settings.maximumWireBytes()),
            sections(builder.configuration, builder.choice()), revisions, Optional.empty(),
            builder.movementRequestPolicy != null ? Optional.of(builder.movementRequestPolicy)
            : sourceManaged ? Optional.empty()
                            : Optional.of(new MovementRequest.Policy(false, false, false)),
            INTERNAL, Optional.of(external(builder)), Optional.ofNullable(builder.commonRepair),
            Optional.ofNullable(repair(builder)),
            composition == null ? Optional.empty() : Optional.of(composition.input()),
            composition == null || composition.common() == null
                ? Optional.empty()
                : Optional.of(sections(composition.common(), composition.commonChoice())),
            composition == null ? Optional.empty()
                                : Optional.ofNullable(composition.commonLimits()),
            Optional.ofNullable(builder.configurationLimits), Optional.ofNullable(builder.preset));
        var budget = ProfileSetup.budget(builder, input, setup);
        NativeProfile.Build built;
        if (sourceManaged)
            built = NativeProfile.create(input, budget.limits());
        else if (builder.movementSelection != null)
            built = NativeProfile.create(input, builder.movementSelection, setup.selectionBytes(),
                                         budget.limits());
        else
            built = NativeProfile.create(input,
                                         new NativeProfile.Catalogue(catalogue, entries(builder),
                                                                     builder.selection, List.of(),
                                                                     setup),
                                         budget.limits());
        boolean published = false;
        try {
            var stats = built.report().statistics();
            var details =
                composition == null
                    ? null
                    : new ProfileComposition.Report(
                          built.report().status(), built.report().movementIssue(), stats.work(),
                          budget.bytes(), stats.conversionPeakBytes(),
                          stats.capture().orElse(
                              new ProfileComposition.CaptureStatistics(0, 0, 0, 0, 0, 0, 0, 0, 0)),
                          stats.staging().orElse(
                              new ProfileComposition.StagingStatistics(0, 0, 0, 0, 0, 0, 0)),
                          stats.tables().orElse(
                              new ProfileComposition.TableStatistics(0, 0, 0, 0)));
            if (built.profile().isEmpty())
                throw new PlanningException(
                    new NavigationPlan.Report(built.report().status(), stats.work(), 0, 0, 0),
                    built.report().cause().orElse(null), null, null, details);
            var owner = built.profile().orElseThrow();
            var value =
                details == null ? BoundProfile.adopt(owner) : BoundProfile.adopt(owner, details);
            published = true;
            return value;
        } finally {
            if (!published)
                built.profile().ifPresent(NativeProfile::close);
        }
    }
}
