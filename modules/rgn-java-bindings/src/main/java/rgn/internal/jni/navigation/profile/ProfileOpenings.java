// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Supplier;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.NativeGeometry;
import rgn.internal.jni.navigation.context.BoundAgentRequest;
import rgn.internal.jni.navigation.context.BoundContext;
import rgn.internal.jni.navigation.context.NativeComposition;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.AnchorValidator;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Profile conveniences compose the same contexts/requests; no search or executor implementation. */
final class ProfileOpenings {
    private ProfileOpenings() {}
    static PlanningException failed(Status status, long work, Throwable cause) {
        return new PlanningException(new NavigationPlan.Report(status, work, 0, 0, 0), cause);
    }
    static final class Setup implements AutoCloseable {
        final NativeProfile profile;
        final long maximumWork, inputBytes;
        long spent;
        BoundContext context;
        BoundAgentRequest request;
        Setup(NativeProfile profile, long maximumWork, long inputBytes) {
            this.profile = profile;
            this.maximumWork = maximumWork;
            this.inputBytes = inputBytes;
        }
        NavigationContext.Limits captureLimits(long variants) { return captureLimits(variants, 0); }
        NavigationContext.Limits captureLimits(long variants, long keys) {
            // This context captures no movement catalogue: the immutable profile supplies it.
            // The attempt caps input and copied payload. Native capture accounts
            // for its fixed context separately, without changing these caps.
            return new NavigationContext.Limits(keys, 0, variants, inputBytes, maximumWork - spent,
                                                inputBytes, inputBytes);
        }
        BoundContext create(Supplier<BoundContext> build) {
            try {
                context = build.get();
            } catch (NavigationContext.CreationException refused) {
                throw failed(refused.report().status(),
                             Math.addExact(spent, refused.report().work()), refused.getCause());
            }
            spent = Math.addExact(spent, context.report().work());
            return context;
        }
        BoundContext composition(NavigationSourceComposition input, boolean repair) {
            var checked = NativeComposition.checkSelection(input, profile, repair,
                                                           maximumWork - spent, inputBytes);
            spent = Math.addExact(spent, checked.work());
            if (checked.status() != Status.READY)
                throw failed(checked.status(), spent, null);
            return create(() -> BoundContext.compositionForOpening(
                input, captureLimits(input.volume().map(v -> (long)v.variants().size()).orElse(0L),
                                     input.limits().maximumMovementKeys())));
        }
        void capture(BoundContext context, long body, AgentPlanRequest.World live,
                     AgentPlanRequest.World snapshot, State initial, State terminal) {
            this.context = context;
            if (spent > maximumWork)
                throw new LinkageError("Context exceeded the profile opening grant");
            // The historical convenience API has no aggregate PMR cap. The actual
            // configuration/source/geometry component caps still apply natively.
            request = context.agent(body, new AgentPlanRequest.Limits(inputBytes));
            if (profile != null)
                request.usingProfile(profile);
            request.in(live).from(initial).goal(terminal);
            if (snapshot != null)
                request.planning(snapshot);
        }
        void anchors(AnchorValidator validator, Attempt attempt) { anchors(validator, attempt, 0); }
        void anchors(AnchorValidator validator, Attempt attempt, long inputWork) {
            if (validator == null)
                return;
            var initial = attempt.initial();
            var terminal = attempt.terminal();
            if (!validAnchor(initial) || !validAnchor(terminal))
                throw failed(Status.INVALID, spent, null);
            Runnable checks = () -> {
                anchor(validator, attempt.body(), initial, inputWork);
                if (!sameAnchor(initial, terminal))
                    anchor(validator, attempt.body(), terminal, inputWork);
            };
            if (profile == null)
                NativeProfile.checkOpeningAnchors(checks);
            else
                profile.checkAnchors(checks);
        }
        private void anchor(AnchorValidator validator, long body, State state, long inputWork) {
            // One credit for dispatch, then the host's actual work. At most
            // two callbacks and O(1) scratch. Geometry, plan preparation and
            // host computation have separate costs.
            // A direct opening holds the initial item credits in reserve.
            // The downstream model/geometry readers spend them only once.
            if (maximumWork - spent <= inputWork)
                throw failed(Status.WORK_LIMIT, spent, null);
            ++spent;
            long available = maximumWork - spent - inputWork;
            MovementValidator.Validation result;
            try {
                result = Objects.requireNonNull(validator.validate(body, state, available));
                Objects.requireNonNull(result.status());
            } catch (Throwable cause) {
                throw failed(Status.CALLBACK_FAILURE, spent, cause);
            }
            if (result.work() < 0 || result.work() > available)
                throw failed(Status.WORK_LIMIT, spent, null);
            spent += result.work();
            switch (result.status()) {
            case READY -> {
            }
            case INVALID, REFUSED, COLLISION, UNSUPPORTED, MISSING_DATA, STALE, WORK_LIMIT ->
                throw failed(result.status(), spent, null);
            default -> throw failed(Status.CALLBACK_FAILURE, spent, null);
            }
        }
        NavigationPlan plan(Revision revision) {
            return profile == null ? request.openStandalone(revision, maximumWork, spent)
                                   : request.open(revision, maximumWork, spent);
        }
        AgentPlanRequest.SessionRevisions revisions(SessionRevisions value, Revision request) {
            return new AgentPlanRequest.SessionRevisions(value.source(), value.graph(), request);
        }
        @Override
        public void close() {
            try {
                if (request != null)
                    request.close();
            } finally {
                if (context != null)
                    context.close();
            }
        }
    }
    static boolean validAnchor(State value) {
        return value != null && value.position() != null && value.velocity() != null &&
            value.support() != null && NativeGeometry.finite(value.position()) &&
            NativeGeometry.finite(value.velocity());
    }
    private static boolean sameAnchor(State first, State second) {
        return first.hostState() == second.hostState() &&
            first.support().equals(second.support()) &&
            NativeGeometry.sameCoordinates(first.position(), second.position()) &&
            NativeGeometry.sameCoordinates(first.velocity(), second.velocity());
    }
    private static void followingAllowed(NativeProfile profile, OrientedFollowing.Binding binding,
                                         boolean session) {
        var issue = profile.followingWorldIssue(binding == null ? null : binding.frame(), session);
        if (issue != Status.READY)
            throw failed(issue, 0, null);
        if (binding != null && !RequestWorld.followingWithin(binding, session))
            throw failed(Status.MEMORY_LIMIT, 0, null);
    }
    private static void followingAllowed(NativeProfile profile,
                                         OrientedFollowing.SessionBinding binding) {
        followingAllowed(profile, binding == null ? null : binding.live(), true);
    }
    static AgentPlanRequest.World world(Revision revision, Vec3 gravity,
                                        MovementValidator validator,
                                        OrientedFollowing.Binding following,
                                        OrientedFollowing.PoseSampler pose) {
        return new AgentPlanRequest.World(revision, gravity, validator,
                                          Optional.ofNullable(following),
                                          Optional.ofNullable(pose));
    }
    private static NavigationContext.GeometryLimits geometry(AttemptLimits limits) {
        return new NavigationContext.GeometryLimits(limits.meshTemporaryBytes(),
                                                    limits.meshRetainedBytes(), limits.meshCells());
    }
    static NavigationContext.Ground ground(Attempt attempt, GroundSource source,
                                           AttemptLimits limits) {
        return new NavigationContext.Ground(attempt.world(), attempt.mesh(), source,
                                            geometry(limits));
    }
    private static void groundAllowed(NativeProfile profile) {
        if (!profile.metadata().ground())
            throw failed(Status.UNSUPPORTED, 0, null);
    }
    static NavigationPlan ground(NativeProfile profile, Attempt attempt, GroundSource source,
                                 AttemptLimits limits, GroundHost host, AnchorValidator anchors,
                                 OrientedFollowing.Binding following, long anchorInputWork) {
        groundAllowed(profile);
        followingAllowed(profile, following, false);
        Objects.requireNonNull(host);
        try (var setup = new Setup(profile, limits.work(), limits.inputBytes())) {
            setup.anchors(anchors, attempt, anchorInputWork);
            var context = setup.create(
                ()
                    -> BoundContext.groundForOpening(ground(attempt, source, limits), host::sample,
                                                     setup.captureLimits(0)));
            setup.capture(context, attempt.body(),
                          world(attempt.world(), attempt.gravity(), host, following, null), null,
                          attempt.initial(), attempt.terminal());
            return setup.plan(attempt.request());
        }
    }
    static GroundSession groundSession(NativeProfile profile, Attempt attempt, GroundSource source,
                                       AttemptLimits limits, SessionRevisions revisions,
                                       GroundHost snapshot, MovementValidator live,
                                       OrientedFollowing.SessionBinding following) {
        groundAllowed(profile);
        followingAllowed(profile, following);
        Objects.requireNonNull(snapshot);
        try (var setup = new Setup(profile, limits.work(), limits.inputBytes())) {
            var context = setup.create(
                ()
                    -> BoundContext.groundForOpening(ground(attempt, source, limits),
                                                     snapshot::sample, setup.captureLimits(0)));
            setup.capture(context, attempt.body(),
                          world(attempt.world(), attempt.gravity(), live,
                                following == null ? null : following.live(), null),
                          world(attempt.world(), attempt.gravity(), snapshot, null,
                                following == null ? null : following.snapshot()),
                          attempt.initial(), attempt.terminal());
            return setup.request.openGroundSession(setup.revisions(revisions, attempt.request()),
                                                   setup.maximumWork, setup.spent);
        }
    }
    private static NavigationContext.Volume volume(VolumeRequest.Attempt attempt) {
        var limits = attempt.limits();
        return new NavigationContext.Volume(
            attempt.world(), attempt.domain(), attempt.variants(),
            new NavigationContext.VolumeSource(limits.sourceBytes(), limits.sourceScratchBytes(),
                                               limits.proposalsPerState()),
            new NavigationContext.GeometryLimits(
                limits.volumeTemporaryBytes(), limits.volumeRetainedBytes(), limits.volumeCells()));
    }
    private static void volumeAllowed(NativeProfile profile) {
        if (!profile.metadata().volume())
            throw failed(Status.UNSUPPORTED, 0, null);
    }
    static NavigationPlan volume(NativeProfile profile, VolumeRequest.Attempt attempt,
                                 VolumeHost host, OrientedFollowing.Binding following) {
        volumeAllowed(profile);
        followingAllowed(profile, following, false);
        Objects.requireNonNull(host);
        try (var setup =
                 new Setup(profile, attempt.limits().work(), attempt.limits().inputBytes())) {
            var context = setup.create(()
                                           -> BoundContext.volumeForOpening(
                                               volume(attempt), host::classify,
                                               setup.captureLimits(attempt.variants().size())));
            setup.capture(context, attempt.body(),
                          world(attempt.world(), attempt.gravity(), host, following, null), null,
                          attempt.start(), attempt.goal());
            return setup.plan(attempt.request());
        }
    }
    static NavigationSession volumeSession(NativeProfile profile, VolumeRequest.Attempt attempt,
                                           SessionRevisions revisions, VolumeHost snapshot,
                                           MovementValidator live,
                                           OrientedFollowing.SessionBinding following) {
        volumeAllowed(profile);
        followingAllowed(profile, following);
        Objects.requireNonNull(snapshot);
        try (var setup =
                 new Setup(profile, attempt.limits().work(), attempt.limits().inputBytes())) {
            var context = setup.create(()
                                           -> BoundContext.volumeForOpening(
                                               volume(attempt), snapshot::classify,
                                               setup.captureLimits(attempt.variants().size())));
            setup.capture(context, attempt.body(),
                          world(attempt.world(), attempt.gravity(), live,
                                following == null ? null : following.live(), null),
                          world(attempt.world(), attempt.gravity(), snapshot, null,
                                following == null ? null : following.snapshot()),
                          attempt.start(), attempt.goal());
            return setup.request.openSession(setup.revisions(revisions, attempt.request()),
                                             setup.maximumWork, setup.spent);
        }
    }
    private static GroundSamplingProvider sampler(GroundHost host, Revision revision) {
        return new GroundSamplingProvider() {
            public Acquisition acquire(long body, long work) {
                return new Acquisition(Status.READY, revision, 0);
            }
            public Samples sample(long body, Revision policy, int polygon, Vec3 point,
                                  long capacity, long work) {
                var result = Objects.requireNonNull(host.sample(polygon, point, work));
                return new Samples(result.status(),
                                   result.status() == Status.READY
                                       ? List.of(Objects.requireNonNull(result.state()))
                                       : List.of(),
                                   result.work());
            }
        };
    }
    private static NavigationSourceComposition mixed(Setup setup, MixedRequest.Attempt attempt,
                                                     GroundHost host,
                                                     VolumeHost.Classifier classifier,
                                                     PlacementRotation frame) {
        var ground = attempt.ground();
        var volume = attempt.volume();
        var limits = attempt.limits();
        long retained;
        try {
            retained =
                Math.addExact(Math.addExact(attempt.groundSource().bytes(), volume.sourceBytes()),
                              limits.inputBytes());
        } catch (ArithmeticException overflow) {
            throw failed(Status.MEMORY_LIMIT, setup.spent, null);
        }
        long keys = Math.addExact(
            Math.addExact((long)attempt.groundMovements().size(), attempt.volumeMovements().size()),
            2);
        var groundInput = new NavigationSourceComposition.Ground(
            new NavigationSourceComposition.GroundBuild(ground.world(), ground.mesh(),
                                                        geometry(limits)),
            attempt.groundSource(), sampler(host, ground.world()),
            new GroundSamplingProvider.Limits(1, NativeContext.controls().stateBytes()),
            attempt.groundMovements());
        var volumeInput =
            setup.profile.metadata().volume()
                ? Optional.of(new NavigationSourceComposition.Volume(
                      new NavigationSourceComposition.VolumeBuild(
                          ground.world(), volume.domain(),
                          new NavigationContext.GeometryLimits(
                              volume.temporaryBytes(), volume.retainedBytes(), volume.cells()),
                          classifier),
                      volume.variants(),
                      new NavigationContext.VolumeSource(volume.sourceBytes(),
                                                         volume.sourceScratchBytes(),
                                                         volume.proposalsPerState()),
                      volume.domain().origin(), attempt.volumeMovements(),
                      Optional.ofNullable(frame)))
                : Optional.<NavigationSourceComposition.Volume>empty();
        var departure = attempt.departure();
        var arrival = attempt.arrival();
        // Two crossings are structural public input, not a limit on generic source composition.
        return new NavigationSourceComposition(
            Optional.of(groundInput), volumeInput,
            List.of(new NavigationSourceComposition.Port(Domain.GROUND, departure.ground()),
                    new NavigationSourceComposition.Port(Domain.VOLUME, departure.volume()),
                    new NavigationSourceComposition.Port(Domain.VOLUME, arrival.volume()),
                    new NavigationSourceComposition.Port(Domain.GROUND, arrival.ground())),
            List.of(new NavigationSourceComposition.Transfer(0, 1, departure.movement(),
                                                             departure.duration()),
                    new NavigationSourceComposition.Transfer(2, 3, arrival.movement(),
                                                             arrival.duration())),
            Domain.GROUND, Domain.GROUND,
            new NavigationSourceComposition.Limits(4, 2, keys, limits.inputBytes(), retained,
                                                   volume.sourceScratchBytes()));
    }
    static NavigationPlan mixed(NativeProfile profile, MixedRequest.Attempt attempt,
                                GroundHost host, VolumeHost.Classifier classifier,
                                PlacementRotation frame, OrientedFollowing.Binding following) {
        groundAllowed(profile);
        followingAllowed(profile, following, false);
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        try (var setup =
                 new Setup(profile, attempt.limits().work(), attempt.limits().inputBytes())) {
            return openMixed(setup, attempt, host, classifier, frame, following, false);
        }
    }
    static NavigationPlan openMixed(Setup setup, MixedRequest.Attempt attempt, GroundHost host,
                                    VolumeHost.Classifier classifier, PlacementRotation frame,
                                    OrientedFollowing.Binding following, boolean direct) {
        var input = mixed(setup, attempt, host, classifier, frame);
        var context = setup.composition(input, false);
        var ground = attempt.ground();
        setup.capture(context, ground.body(),
                      world(ground.world(), ground.gravity(), host, following, null), null,
                      ground.initial(), ground.terminal());
        return direct
            ? setup.request.openStandalone(ground.request(), setup.maximumWork, setup.spent)
            : setup.plan(ground.request());
    }
    static MixedSession mixedSession(NativeProfile profile, MixedRequest.Attempt attempt,
                                     SessionRevisions revisions, GroundHost snapshot,
                                     VolumeHost.Classifier classifier, MovementValidator live,
                                     PlacementRotation frame,
                                     OrientedFollowing.SessionBinding following) {
        var domains = profile.metadata();
        if (!domains.ground() || !domains.volume())
            throw failed(Status.UNSUPPORTED, 0, null);
        followingAllowed(profile, following);
        try (var setup =
                 new Setup(profile, attempt.limits().work(), attempt.limits().inputBytes())) {
            var input = mixed(setup, attempt, snapshot, classifier, frame);
            var context = setup.composition(input, true);
            var ground = attempt.ground();
            setup.capture(context, ground.body(),
                          world(ground.world(), ground.gravity(), live,
                                following == null ? null : following.live(), null),
                          world(ground.world(), ground.gravity(), snapshot, null,
                                following == null ? null : following.snapshot()),
                          ground.initial(), ground.terminal());
            return setup.request.openMixedSession(setup.revisions(revisions, ground.request()),
                                                  setup.maximumWork, setup.spent);
        }
    }
}
