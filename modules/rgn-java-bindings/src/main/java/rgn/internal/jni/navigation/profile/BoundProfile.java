// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.Objects;
import java.util.Optional;
import java.util.Set;
import java.util.function.Supplier;
import rgn.geometry.PlacementRotation;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.navigation.steering.BoundPhase;
import rgn.internal.jni.support.NativeOwner;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.AnchorValidator;
import rgn.movement.MovementModel;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Status;

/** Entire profile contract over one native immutable profile; no resolver or execution state. */
public final class BoundProfile
    extends NativeOwner.View implements NavigationProfile, NativeProfile.Binding {
    private final NativeProfile peer;
    private final long setupWork;
    private final Optional<ProfileComposition.Report> composition;
    private final Optional<NavigationRequest.Report> navigation;
    private final Optional<MovementRequest.Report> movements;
    private final Optional<NavigationSections.Report> sections;
    private BoundProfile(NativeProfile peer, Optional<ProfileComposition.Report> composition,
                         Optional<NavigationRequest.Report> navigation,
                         Optional<MovementRequest.Report> movements,
                         Optional<NavigationSections.Report> sections) {
        super(peer);
        this.peer = peer;
        setupWork = peer.inspect().statistics().work();
        this.composition = composition;
        this.navigation = navigation;
        this.movements = movements;
        this.sections = sections;
    }
    /** Adopts the actual owner. An internal root without public DSL composition has no such report. */
    public static BoundProfile adopt(NativeProfile peer) {
        Objects.requireNonNull(peer).checkOpen();
        return new BoundProfile(peer, Optional.empty(), Optional.empty(), Optional.empty(),
                                Optional.empty());
    }
    static BoundProfile adopt(NativeProfile peer, ProfileComposition.Report composition) {
        Objects.requireNonNull(peer).checkOpen();
        return new BoundProfile(peer, Optional.of(composition), Optional.empty(), Optional.empty(),
                                Optional.empty());
    }
    private static <T> T call(Supplier<T> operation) {
        if (NativeRawQuery.ownerCallActive())
            throw failure(Status.REENTRANT, 0, null, null);
        try {
            return operation.get();
        } catch (WrongThreadException cause) {
            throw failure(Status.WRONG_THREAD, 0, cause, null);
        } catch (NavigationContext.CreationException cause) {
            throw failure(cause.report().status(), cause.report().work(), cause.getCause(), null);
        }
    }
    private static PlanningException failure(Status status, long work, Throwable cause,
                                             MovementRequest.Report movements) {
        return new PlanningException(new NavigationPlan.Report(status, work, 0, 0, 0), cause,
                                     movements);
    }
    private BoundProfile publish(NativeProfile.Report report, Optional<NativeProfile> child,
                                 Optional<NavigationRequest.Report> navigation,
                                 Optional<MovementRequest.Report> movements,
                                 Optional<NavigationSections.Report> sections) {
        boolean published = false;
        try {
            if (child.isEmpty())
                throw failure(report.status(), report.statistics().work(),
                              report.cause().orElse(null), movements.orElse(null));
            var value = new BoundProfile(child.orElseThrow(), Optional.empty(), navigation,
                                         movements, sections);
            published = true;
            return value;
        } finally {
            if (!published)
                child.ifPresent(NativeProfile::close);
        }
    }
    /** Borrow an immutable profile during a synchronous host reply. JNI rechecks
     * the thread and peer before retaining only the selected C++ movement. */
    public static NativeProfile borrowProfile(NavigationProfile value) {
        if (!(Objects.requireNonNull(value) instanceof BoundProfile bound))
            throw new IllegalArgumentException("An RGN JNI profile is required");
        bound.peer.checkOpen();
        return bound.peer;
    }

    @Override
    public NativeProfile nativeProfile() {
        return call(() -> {
            enter();
            leave();
            return peer;
        });
    }
    @Override
    public Optional<ProfileComposition.Report> compositionReport() {
        return composition;
    }
    @Override
    public TuningRead tuning(TuningLimits limits) {
        return call(() -> {
            var read = nativeProfile().read(false, new NativeProfile.InspectionLimits(
                limits.keyBytes(), limits.passes(), limits.weights(), limits.work()));
            return new TuningRead(read.status(), read.info().map(info -> {
                var values = info.values();
                return new Tuning(values.search(), values.sequence(), values.execution(),
                                  values.maximumPathBytes(), values.smoothing(), values.following(),
                                  values.routePreference());
            }), read.work());
        });
    }
    @Override
    public long setupWork() {
        return setupWork;
    }
    @Override
    public MovementRequest.Configuration movementConfiguration() {
        return call(() -> nativeProfile().inspectMovementConfiguration());
    }
    @Override
    public MovementLookup findMovement(String key, MovementView view, long maximumWork,
                                       InspectionLimits limits) {
        return call(() -> nativeProfile().findMovement(key, view, maximumWork, limits));
    }
    @Override
    public MovementRead movementAt(long index, MovementView view, long maximumWork,
                                   InspectionLimits limits) {
        return call(() -> nativeProfile().movementAt(index, view, maximumWork, limits));
    }
    @Override
    public MovementModel.Build modelAt(long index, MovementView view, ModelCaptureLimits limits) {
        return call(() -> nativeProfile().modelAt(index, view, limits));
    }
    @Override
    public Set<Domain> routingDomains() {
        return call(() -> {
            var value = nativeProfile().metadata();
            return value.ground() && value.volume() ? Set.of(Domain.GROUND, Domain.VOLUME)
            : value.ground()                        ? Set.of(Domain.GROUND)
                                                    : Set.of(Domain.VOLUME);
        });
    }
    @Override
    public Optional<RepairChoice> repairChoice() {
        return call(() -> nativeProfile().metadata().repair());
    }
    @Override
    public Optional<NavigationRequest.Report> requestReport() {
        return navigation;
    }
    @Override
    public Optional<MovementRequest.Report> movementRequestReport() {
        return movements;
    }
    @Override
    public Optional<NavigationSections.Report> sectionRequestReport() {
        return sections;
    }
    @Override
    public BoundProfile forRequest(NavigationRequest request, NavigationRequest.Limits limits) {
        return call(() -> {
            var built = nativeProfile().request(request, limits);
            return publish(built.report(), built.profile(), built.requestReport(), Optional.empty(),
                           Optional.empty());
        });
    }
    @Override
    public BoundProfile forRequest(NavigationRequest request, MovementRequest movements,
                                   MovementRequest.Limits limits) {
        return call(() -> {
            var built = nativeProfile().request(request, movements, limits);
            return publish(built.report(), built.profile(), built.requestReport().navigation(),
                           Optional.of(built.requestReport()), Optional.empty());
        });
    }
    @Override
    public BoundProfile forRequest(NavigationRequest request, NavigationSections sections,
                                   NavigationSections.Limits limits) {
        return call(() -> {
            var built = nativeProfile().request(request, sections, limits);
            var movement = built.requestReport().movement();
            return publish(built.report(), built.profile(), movement.navigation(),
                           Optional.of(movement), Optional.of(built.requestReport()));
        });
    }
    @Override
    public BoundProfile forRequest(NavigationRequest request, NavigationSections sections,
                                   MovementRequest movements, NavigationSections.Limits limits) {
        return call(() -> {
            var built = nativeProfile().request(request, sections, movements, limits);
            var movement = built.requestReport().movement();
            return publish(built.report(), built.profile(), movement.navigation(),
                           Optional.of(movement), Optional.of(built.requestReport()));
        });
    }
    @Override
    public NavigationPlan openGround(Attempt attempt, GroundSource source, AttemptLimits limits,
                                     GroundHost host, AnchorValidator anchors) {
        return call(()
                        -> ProfileOpenings.ground(nativeProfile(), attempt, source, limits, host,
                                                  anchors, null, 0));
    }
    @Override
    public NavigationPlan openGroundWithOrientation(Attempt attempt, GroundSource source,
                                                    AttemptLimits limits, GroundHost host,
                                                    AnchorValidator anchors,
                                                    OrientedFollowing.Binding following) {
        return call(()
                        -> ProfileOpenings.ground(nativeProfile(), attempt, source, limits, host,
                                                  anchors, Objects.requireNonNull(following), 0));
    }
    @Override
    public GroundSession openGroundSession(Attempt attempt, GroundSource source,
                                           AttemptLimits limits, SessionRevisions revisions,
                                           GroundHost snapshot, MovementValidator live) {
        return openGroundSession(attempt, source, limits, revisions, snapshot, live, null);
    }
    @Override
    public GroundSession openGroundSession(Attempt attempt, GroundSource source,
                                           AttemptLimits limits, SessionRevisions revisions,
                                           GroundHost snapshot, MovementValidator live,
                                           OrientedFollowing.SessionBinding following) {
        return call(()
                        -> ProfileOpenings.groundSession(nativeProfile(), attempt, source, limits,
                                                         revisions, snapshot, live, following));
    }
    @Override
    public NavigationPlan openVolume(VolumeRequest.Attempt attempt, VolumeHost host) {
        return call(() -> ProfileOpenings.volume(nativeProfile(), attempt, host, null));
    }
    @Override
    public NavigationPlan openVolumeWithOrientation(VolumeRequest.Attempt attempt, VolumeHost host,
                                                    OrientedFollowing.Binding following) {
        return call(()
                        -> ProfileOpenings.volume(nativeProfile(), attempt, host,
                                                  Objects.requireNonNull(following)));
    }
    @Override
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt,
                                               SessionRevisions revisions, VolumeHost snapshot,
                                               MovementValidator live) {
        return openVolumeSession(attempt, revisions, snapshot, live, null);
    }
    @Override
    public NavigationSession openVolumeSession(VolumeRequest.Attempt attempt,
                                               SessionRevisions revisions, VolumeHost snapshot,
                                               MovementValidator live,
                                               OrientedFollowing.SessionBinding following) {
        return call(()
                        -> ProfileOpenings.volumeSession(nativeProfile(), attempt, revisions,
                                                         snapshot, live, following));
    }
    @Override
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host,
                                    VolumeHost.Classifier classifier) {
        return call(
            () -> ProfileOpenings.mixed(nativeProfile(), attempt, host, classifier, null, null));
    }
    @Override
    public NavigationPlan openMixed(MixedRequest.Attempt attempt, GroundHost host,
                                    VolumeHost.Classifier classifier, PlacementRotation frame) {
        return call(()
                        -> ProfileOpenings.mixed(nativeProfile(), attempt, host, classifier,
                                                 Objects.requireNonNull(frame), null));
    }
    @Override
    public NavigationPlan openMixedWithOrientation(MixedRequest.Attempt attempt, GroundHost host,
                                                   VolumeHost.Classifier classifier,
                                                   PlacementRotation frame,
                                                   OrientedFollowing.Binding following) {
        return call(()
                        -> ProfileOpenings.mixed(nativeProfile(), attempt, host, classifier, frame,
                                                 Objects.requireNonNull(following)));
    }
    @Override
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, VolumeHost.Classifier classifier,
                                         MovementValidator live) {
        return openMixedSession(attempt, revisions, snapshot, classifier, live, null, null);
    }
    @Override
    public MixedSession openMixedSession(MixedRequest.Attempt attempt, SessionRevisions revisions,
                                         GroundHost snapshot, VolumeHost.Classifier classifier,
                                         MovementValidator live, PlacementRotation frame,
                                         OrientedFollowing.SessionBinding following) {
        return call(()
                        -> ProfileOpenings.mixedSession(nativeProfile(), attempt, revisions,
                                                        snapshot, classifier, live, frame,
                                                        following));
    }
    @Override
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host) {
        return prepareSteeringPhase(request, host, null);
    }
    @Override
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host,
                                                          SteeringPhase.Boundary boundary) {
        return preparePhase(() -> nativeProfile().prepareSteeringPhase(request, host, boundary));
    }
    @Override
    public SteeringPhase.Preparation prepareSteeringPhase(SteeringRecipe recipe,
                                                          SteeringPhase.ProfileRequest request,
                                                          SteeringPhase.Host host) {
        return prepareSteeringPhase(recipe, request, host, null);
    }
    @Override
    public SteeringPhase.Preparation
    prepareSteeringPhase(SteeringRecipe recipe, SteeringPhase.ProfileRequest request,
                         SteeringPhase.Host host, SteeringPhase.Boundary boundary) {
        return preparePhase(
            () -> nativeProfile().prepareSteeringPhase(recipe, request, host, boundary));
    }
    private static SteeringPhase.Preparation
    preparePhase(Supplier<SteeringPhase.Preparation> operation) {
        if (NativeRawQuery.ownerCallActive())
            return BoundPhase.refusedPreparation(Status.REENTRANT);
        return call(operation);
    }
    @Override
    public void close() {
        call(() -> {
            peer.close();
            return null;
        });
    }
}
