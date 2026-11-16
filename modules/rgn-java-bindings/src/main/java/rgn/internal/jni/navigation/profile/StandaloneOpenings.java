// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.ArrayList;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.function.Function;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.context.BoundContext;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.AnchorValidator;
import rgn.movement.CubicMovement;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationOptions;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.IncrementalResources;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.AgentPlanRequest.SessionRevisions;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumePlanner.SessionInput;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Assembles public requests that provide movement declarations directly. */
public final class StandaloneOpenings {
    private StandaloneOpenings() {}

    private static void available() {
        if (NativeRawQuery.ownerCallActive())
            throw ProfileOpenings.failed(Status.REENTRANT, 0, null);
    }
    private static void validVolumeAnchor(State state) {
        if (state == null || state.support() == null || state.support().isPresent())
            throw ProfileOpenings.failed(Status.INVALID, 0, null);
    }
    private static NativeProfile.Settings settings(SearchStrategy strategy, Search search,
                                                   PreparationSettings physics, long checkBytes,
                                                   Sequence sequence, long samplingBytes,
                                                   long pathBytes, NativeProfile.Domains domains,
                                                   Options options, SessionOpening session) {
        return new NativeProfile.Settings(
            session == null ? AlgorithmKey.of(strategy) : AlgorithmKey.of(session.strategy()),
            search, new Checks(checkBytes, physics.positionError(), physics.velocityError()),
            sequence,
            new Execution(physics.positionError(), physics.velocityError(), physics.timeError(),
                          physics.maximumStep(), samplingBytes),
            pathBytes, Optional.ofNullable(session).map(SessionOpening::limits), options.steering(),
            options.smoothing(), options.following(), Optional.empty(), Optional.empty(), domains);
    }

    private record SessionOpening(IncrementalStrategy strategy, SessionRevisions revisions,
                                  IncrementalResources limits, MovementValidator live) {
        SessionOpening(IncrementalStrategy strategy, Revision source, Revision graph,
                       Revision request, Revision world, long scratch, long changed,
                       MovementValidator live) {
            this(Objects.requireNonNull(strategy), new SessionRevisions(source, graph, request),
                 new IncrementalResources(scratch, changed), Objects.requireNonNull(live));
            if (!valid(source) || !valid(graph) || !valid(request) || !valid(world))
                throw ProfileOpenings.failed(Status.INVALID, 0, null);
        }
        private static boolean valid(Revision revision) {
            return revision != null && revision.identity() != 0 && revision.revision() != 0;
        }
        GroundSession openGround(ProfileOpenings.Setup setup) {
            return setup.request.openStandaloneGroundSession(revisions, setup.maximumWork,
                                                             setup.spent, limits.changedStates());
        }
        NavigationSession openVolume(ProfileOpenings.Setup setup) {
            return setup.request.openStandaloneSession(revisions, setup.maximumWork, setup.spent,
                                                       limits.changedStates());
        }
    }
    private record
        Options(Optional<SmoothingSelection> smoothing, Optional<Following> following,
                Optional<SteeringSettings> steering, NativeProfile.ConversionLimits conversion,
                NativeProfile.ResolutionLimits resolution) {
        static Options read(NavigationOptions value, OrientedFollowing.Options orientation,
                            long builtinKeyBytes, long spent) {
            long keyBucket = builtinKeyBytes;
            long keyLength = builtinKeyBytes;
            long passes = 0;
            long weights = 0;
            long copiedBytes = 0;
            long followingBytes = 0;
            long followingCandidates = 0;
            var smoothing = Optional.<SmoothingSelection>empty();
            var following = Optional.<Following>empty();
            var steering = Optional.<SteeringSettings>empty();
            if (value != null && value.smoothing() != null) {
                var settings = value.smoothing();
                passes = settings.strategies().size();
                if (passes == 0)
                    throw ProfileOpenings.failed(Status.INVALID, spent, null);
                long bytes = NativeContext.smoothingSelectionBytes();
                if (passes > settings.limits().maximumConfigurationBytes() / bytes)
                    throw ProfileOpenings.failed(Status.MEMORY_LIMIT, spent, null);
                keyBucket += passes * bytes;
                keyLength = Math.max(keyLength, bytes);
                smoothing = Optional.of(SmoothingSelection.builtin(settings));
            }
            if (value != null && value.following() != null) {
                var settings = value.following();
                var limits = settings.limits();
                weights = settings.weights().size();
                if (weights > limits.maximumCandidates())
                    throw ProfileOpenings.failed(Status.MEMORY_LIMIT, spent, null);
                boolean strategyRequired = orientation == null || weights != 0;
                if ((orientation == null && weights == 0) ||
                    (strategyRequired && settings.strategy() == null))
                    throw ProfileOpenings.failed(Status.INVALID, spent, null);
                long strategyBytes =
                    optionalKeyBytes(settings.strategy(), limits.maximumKeyBytes());
                copiedBytes = strategyBytes + weights * Double.BYTES;
                keyLength = Math.max(keyLength, strategyBytes);
                long fixed = NativeContext.linearFollowingInputBytes() +
                             (settings.velocity().fleeDistance().isPresent() ? Double.BYTES : 0);
                OrientedFollowing.Policy policy = null;
                if (orientation != null) {
                    var axes = orientation.axes();
                    if (axes.facing() == null)
                        throw ProfileOpenings.failed(Status.INVALID, spent, null);
                    long radial = optionalKeyBytes(axes.radial(), limits.maximumKeyBytes());
                    long tangential = optionalKeyBytes(axes.tangential(), limits.maximumKeyBytes());
                    long facing = ProfileInputs.keyBytes(axes.facing(), limits.maximumKeyBytes());
                    copiedBytes += radial + tangential + facing;
                    keyLength = Math.max(keyLength, Math.max(facing, Math.max(radial, tangential)));
                    fixed += orientedBytes(axes);
                    if (orientation.avoidance() != null) {
                        // One tracking error, neighbor cap, subdivision cap and
                        // reserved tag in the existing logical input footprint.
                        fixed += Double.BYTES + Long.BYTES + 2 * Integer.BYTES;
                    }
                    policy = new OrientedFollowing.Policy(settings, axes, orientation.frame(),
                                                          orientation.avoidance());
                }
                if (limits.maximumWireBytes() < fixed ||
                    copiedBytes > limits.maximumWireBytes() - fixed)
                    throw ProfileOpenings.failed(Status.MEMORY_LIMIT, spent, null);
                keyBucket += copiedBytes - weights * Double.BYTES;
                followingCandidates = limits.maximumCandidates();
                followingBytes = limits.maximumConfigurationBytes();
                following = Optional.of(
                    ProfileAssembly.following(settings, policy, limits.maximumWireBytes()));
                steering = Optional.of(ProfileAssembly.steering(settings, policy));
            }
            return new Options(
                smoothing, following, steering,
                new NativeProfile.ConversionLimits(copiedBytes, keyBucket, passes, weights),
                new NativeProfile.ResolutionLimits(keyLength, 0, 0, 0, 0, followingCandidates,
                                                   followingBytes));
        }
        private static long optionalKeyBytes(String value, long maximum) {
            return value == null ? 0 : ProfileInputs.keyBytes(value, maximum);
        }
        private static long orientedBytes(OrientedFollowing.Axes axes) {
            // Count only the present copyable values. O(1) time/space here,
            // excluding the separate UTF-8 and weight scans.
            long bytes = NativeContext.orientedFollowingInputBytes();
            if (axes.tangentNormal() != null)
                bytes += 3 * Double.BYTES;
            if (axes.facingNormal() != null)
                bytes += 3 * Double.BYTES;
            if (axes.reversalAxis() != null)
                bytes += 3 * Double.BYTES;
            if (axes.prediction() != null) {
                // One scalar and the optional acceleration's slot.
                bytes += Double.BYTES + Long.BYTES;
                if (axes.prediction().maximumAcceleration().isPresent())
                    bytes += Double.BYTES;
            }
            if (axes.range() != null)
                bytes += 4 * Double.BYTES;
            if (axes.tangentialSpeed().isPresent())
                bytes += Double.BYTES;
            return bytes;
        }
        NativeContext.Configuration prepare(Revision revision, NativeProfile.Settings settings,
                                            ProfileOpenings.Setup opening) {
            var setup = new NativeContext.ConfigurationSetup(
                revision, settings, conversion.keyBytes(), conversion.passes(),
                conversion.weights(), resolution);
            var built = NativeContext.prepareConfiguration(setup, conversion.bytes(),
                                                           opening.maximumWork - opening.spent);
            opening.spent += built.work();
            return built.configuration().orElseThrow(
                () -> ProfileOpenings.failed(built.status(), opening.spent, null));
        }
    }
    private static final class Choices implements AutoCloseable {
        final ArrayList<NativeContext.Choice> values;
        final int maximumChoices;
        final long inputBytes, capturedBytes, builtinKeyBytes, inputWork;
        final long modelControlBytes = NativeModel.controls().peerBytes();

        Choices(int geometryCount, long geometryStride, int variants, int choices, long choiceCap,
                long maximumInputBytes, long work) {
            if (geometryCount <= 0 || choices <= 0)
                throw ProfileOpenings.failed(Status.INVALID, 0, null);
            long choiceBytes = NativeContext.choiceBytes();
            long geometryBytes = geometryCount * geometryStride;
            if (choices > choiceCap || geometryBytes > maximumInputBytes ||
                choices > (maximumInputBytes - geometryBytes) / choiceBytes)
                throw ProfileOpenings.failed(Status.MEMORY_LIMIT, 0, null);
            if (geometryCount > work || choices > work - geometryCount)
                throw ProfileOpenings.failed(Status.WORK_LIMIT, 0, null);
            // O(1) preflight. The raw input cap holds geometry and logical choices.
            // JNI separately owns one duration per choice. Geometry and context
            // convert sequentially. Host/allocator/VM overhead is separate.
            inputBytes = geometryBytes;
            builtinKeyBytes = choiceBytes;
            inputWork = (long)geometryCount + choices;
            capturedBytes = choices * (choiceBytes + Double.BYTES) + variants * geometryStride;
            maximumChoices = choices;
            values = new ArrayList<>(choices);
        }

        void add(CubicMovement movement, OptionalDouble acceleration, boolean poseFromWorld,
                 ProfileOpenings.Setup setup) {
            if (values.size() == maximumChoices)
                throw ProfileOpenings.failed(Status.INVALID, setup.spent, null);
            var description =
                MovementValues.description(movement, acceleration, poseFromWorld, Optional.empty());
            // Raw APIs bound the number of fixed-size declared interpreters.
            // They have no independent retained-byte quota for those controls.
            var built = NativeModel.declared(
                movement.model(), description, null,
                new NativeModel.CreationLimits(Long.MAX_VALUE, modelControlBytes, 0,
                                               setup.maximumWork - setup.spent));
            setup.spent += built.info().work();
            if (built.model().isEmpty())
                throw ProfileOpenings.failed(built.status(), setup.spent, null);
            var model = (NativeModel)built.model().orElseThrow();
            boolean retained = false;
            try {
                values.add(new NativeContext.Choice(model, movement.generationDistance(),
                                                    movement.duration()));
                retained = true;
            } finally {
                if (!retained)
                    model.close();
            }
        }
        NativeContext.Standalone configure(NativeContext.Configuration configuration, long work) {
            if (values.size() != maximumChoices)
                throw ProfileOpenings.failed(Status.INVALID, work, null);
            return new NativeContext.Standalone(configuration, values);
        }
        NavigationContext.Limits limits(long work, int variants) {
            return new NavigationContext.Limits(values.size(), values.size(), variants,
                                                capturedBytes, work, inputBytes, Long.MAX_VALUE);
        }
        @Override
        public void close() {
            for (int index = values.size() - 1; index >= 0; --index)
                values.get(index).model().close();
        }
    }

    private static OrientedFollowing.Binding callbacks(OrientedFollowing.Options orientation) {
        if (orientation == null)
            return null;
        // The public option cap was checked as a whole. The JNI request's
        // fixed global references are managed separately from its payload.
        return new OrientedFollowing.Binding(orientation.frame(), orientation.host(),
                                             orientation.pose(), Long.MAX_VALUE);
    }

    private static void capture(ProfileOpenings.Setup setup, BoundContext context, long body,
                                Revision revision, Vec3 gravity, MovementValidator host,
                                OrientedFollowing.Options orientation, SessionOpening session,
                                State start, State goal) {
        var live = ProfileOpenings.world(revision, gravity, session == null ? host : session.live(),
                                         callbacks(orientation), null);
        var snapshot = session == null
                           ? null
                           : ProfileOpenings.world(revision, gravity, host, null,
                                                   orientation == null ? null : orientation.pose());
        setup.capture(context, body, live, snapshot, start, goal);
    }

    public static NavigationPlan ground(GroundRequest request, GroundHost host,
                                        AnchorValidator anchors, NavigationOptions options) {
        return ground(request, host, anchors, options, null, null,
                      setup -> setup.plan(request.request()));
    }
    public static NavigationPlan groundOriented(GroundRequest request, GroundHost host,
                                                AnchorValidator anchors,
                                                OrientedFollowing.Options orientation) {
        return ground(request, host, anchors, orientation.common(), orientation, null,
                      setup -> setup.plan(request.request()));
    }
    public static GroundSession groundSession(GroundSession.Input input,
                                              IncrementalStrategy strategy, GroundHost snapshot,
                                              MovementValidator live, NavigationOptions options,
                                              OrientedFollowing.Options orientation) {
        available();
        var request = input.ground();
        var session = new SessionOpening(strategy, input.source(), input.graph(), request.request(),
                                         request.world(), input.searchScratchBytes(),
                                         input.changedStates(), live);
        return ground(request, snapshot, null, orientation == null ? options : orientation.common(),
                      orientation, session, session::openGround);
    }
    private static <T> T ground(GroundRequest request, GroundHost host, AnchorValidator anchors,
                                NavigationOptions options, OrientedFollowing.Options orientation,
                                SessionOpening session, Function<ProfileOpenings.Setup, T> open) {
        available();
        Objects.requireNonNull(host);
        var caps = request.limits();
        var declared = request.settings();
        var attempt = new GroundRequest.Attempt(request.world(), request.request(), request.body(),
                                                request.mesh(), request.gravity(), request.start(),
                                                request.goal());
        var source = new GroundSource(declared.edgeSpacing(), declared.projectionDistance(),
                                      caps.sourceStates(), caps.sourceBytes());
        try (var choices = new Choices(
                 request.mesh().triangles().size(), NativeGroundMesh.controls().triangleBytes(), 0,
                 request.moves().size(), caps.movementChoices(), caps.inputBytes(), caps.work());
             var setup = new ProfileOpenings.Setup(null, caps.work(), Long.MAX_VALUE)) {
            // Direct oriented options are admitted before the explicit host
            // anchor calls, just like the original convenience entry point.
            var oriented = orientation == null
                               ? null
                               : Options.read(options, orientation, choices.builtinKeyBytes, 0);
            setup.anchors(anchors, attempt, choices.inputWork);
            var selected = oriented == null
                               ? Options.read(options, null, choices.builtinKeyBytes, setup.spent)
                               : oriented;
            var settings =
                settings(declared.strategy(),
                         new Search(caps.searchStates(), caps.queueEntries(), caps.searchBytes()),
                         new PreparationSettings(declared.positionError(), declared.velocityError(),
                                                 declared.timeError(), declared.maximumStep()),
                         caps.checkBytes(),
                         new Sequence(caps.sequencePhases(), caps.sequenceScratchBytes(),
                                      caps.sequenceBytes()),
                         caps.samplingBytes(), caps.pathBytes(), NativeProfile.Domains.GROUND,
                         selected, session);
            try (var configuration = selected.prepare(request.request(), settings, setup)) {
                for (var move : request.moves())
                    choices.add(move, OptionalDouble.empty(), orientation != null, setup);
                var context = setup.create(
                    ()
                        -> BoundContext.groundForOpening(
                            ProfileOpenings.ground(attempt, source,
                                                   GroundRequest.AttemptLimits.from(caps)),
                            host::sample, choices.limits(caps.work() - setup.spent, 0),
                            choices.configure(configuration, setup.spent), choices.capturedBytes));
                capture(setup, context, request.body(), request.world(), request.gravity(), host,
                        orientation, session, request.start(), request.goal());
                return open.apply(setup);
            }
        }
    }
    public static NavigationPlan volume(VolumeRequest request, VolumeHost host,
                                        NavigationOptions options) {
        return volume(request, host, options, null, null, setup -> setup.plan(request.request()));
    }
    public static NavigationPlan volumeOriented(VolumeRequest request, VolumeHost host,
                                                OrientedFollowing.Options orientation) {
        return volume(request, host, orientation.common(), orientation, null,
                      setup -> setup.plan(request.request()));
    }
    public static NavigationSession volumeSession(SessionInput input, IncrementalStrategy strategy,
                                                  VolumeHost snapshot, MovementValidator live,
                                                  NavigationOptions options,
                                                  OrientedFollowing.Options orientation) {
        available();
        var request = input.volume();
        var session = new SessionOpening(strategy, input.source(), input.graph(), request.request(),
                                         request.world(), input.searchScratchBytes(),
                                         input.changedStates(), live);
        return volume(request, snapshot, orientation == null ? options : orientation.common(),
                      orientation, session, session::openVolume);
    }
    private static <T> T volume(VolumeRequest request, VolumeHost host, NavigationOptions options,
                                OrientedFollowing.Options orientation, SessionOpening session,
                                Function<ProfileOpenings.Setup, T> open) {
        available();
        Objects.requireNonNull(host);
        var caps = request.limits();
        var preparation = caps.preparation();
        var declared = request.settings();
        int variants = request.variants().size();
        try (var choices = new Choices(variants, NativeContext.controls().variantBytes(), variants,
                                       request.moves().size(), preparation.movementChoices(),
                                       preparation.inputBytes(), preparation.work());
             var setup = new ProfileOpenings.Setup(null, preparation.work(), Long.MAX_VALUE)) {
            validVolumeAnchor(request.start());
            validVolumeAnchor(request.goal());
            var selected = Options.read(options, orientation, choices.builtinKeyBytes, setup.spent);
            var settings = settings(
                declared.strategy(),
                new Search(caps.searchStates(), caps.queueEntries(), caps.searchBytes()),
                declared.execution(), preparation.checkBytes(),
                new Sequence(preparation.sequencePhases(), preparation.sequenceScratchBytes(),
                             preparation.sequenceBytes()),
                preparation.samplingBytes(), caps.pathBytes(), NativeProfile.Domains.VOLUME,
                selected, session);
            var source = new NavigationContext.Volume(
                request.world(), request.domain(), request.variants(),
                new NavigationContext.VolumeSource(caps.sourceBytes(), caps.sourceScratchBytes(),
                                                   caps.proposalsPerState()),
                new NavigationContext.GeometryLimits(
                    caps.volumeTemporaryBytes(), caps.volumeRetainedBytes(), caps.volumeCells()));
            try (var configuration = selected.prepare(request.request(), settings, setup)) {
                for (var move : request.moves())
                    choices.add(move.movement(),
                                OptionalDouble.of(move.maximumControlAcceleration()),
                                orientation != null, setup);
                var context = setup.create(
                    ()
                        -> BoundContext.volumeForOpening(
                            source, host::classify,
                            choices.limits(preparation.work() - setup.spent, variants),
                            choices.configure(configuration, setup.spent), choices.capturedBytes));
                capture(setup, context, request.body(), request.world(), request.gravity(), host,
                        orientation, session, request.start(), request.goal());
                return open.apply(setup);
            }
        }
    }
}
