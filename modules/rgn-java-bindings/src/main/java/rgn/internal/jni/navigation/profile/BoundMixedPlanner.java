// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.TreeMap;
import rgn.geometry.PlacementRotation;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.CubicMovement;
import rgn.movement.MovementDescription;
import rgn.movement.State;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.mixed.MixedPlanner;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.HostedMove;
import rgn.navigation.profile.NavigationProfile.Limits;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.support.Revision;
import rgn.support.Status;

/** Direct Mixed inputs use the same native catalogue and plan as resolved-profile requests. */
public final class BoundMixedPlanner implements MixedPlanner {
    private static final int TRANSFERS = 2;
    // The compact direct x64 input contains scalar records, without native object controls.
    private static final long VECTOR_BYTES = 3L * Double.BYTES;
    private static final long STATE_BYTES = 2 * VECTOR_BYTES + 3L * Long.BYTES;
    private static final long MOVE_BYTES = 2L * Long.BYTES + 8L * Double.BYTES + 4L * Integer.BYTES;
    private static final long PORT_BYTES = 2 * STATE_BYTES + MOVE_BYTES;
    private static final long FRAME_BYTES = 4L * Integer.BYTES + VECTOR_BYTES + 3L * Double.BYTES;
    private static final int ORDINAL_BYTES = Long.toUnsignedString(-1L).length();

    @Override
    public NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier) {
        return open(request, host, classifier, null, null);
    }
    @Override
    public NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier,
                               PlacementRotation frame) {
        return open(request, host, classifier, Objects.requireNonNull(frame), null);
    }
    @Override
    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
                                            Classifier classifier,
                                            PlanSmoothing.Settings smoothing) {
        return open(request, host, classifier, null, Objects.requireNonNull(smoothing));
    }
    @Override
    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
                                            Classifier classifier, PlacementRotation frame,
                                            PlanSmoothing.Settings smoothing) {
        return open(request, host, classifier, Objects.requireNonNull(frame),
                    Objects.requireNonNull(smoothing));
    }

    private static NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier,
                                       PlacementRotation frame, PlanSmoothing.Settings smoothing) {
        if (NativeRawQuery.ownerCallActive())
            throw ProfileOpenings.failed(Status.REENTRANT, 0, null);
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        var ground = request.ground();
        var volume = request.volume();
        var caps = ground.limits();
        int groundCount = ground.moves().size();
        int volumeCount = volume.moves().size();
        int triangles = ground.mesh().triangles().size();
        int variants = volume.variants().size();
        long total = (long)groundCount + volumeCount + TRANSFERS;
        long frameWork = frame == null ? 0 : 1;
        preflight(caps, groundCount, volumeCount, triangles, variants, total, frameWork);
        var departure = request.departure();
        var arrival = request.arrival();
        if (!supported(ground.start(), true) || !supported(ground.goal(), true) ||
            !valid(departure) || !valid(arrival) ||
            frame != null && (!nonnegative(frame.maximumPositionError()) ||
                              !nonnegative(frame.maximumVelocityError()) ||
                              frame.rotation().inspect().status() != Status.READY))
            throw ProfileOpenings.failed(Status.INVALID, frameWork, null);
        var settings = ground.settings();
        var revision = ground.request();
        try (var models = new Models((int)total, caps.work(), frameWork);
             var builder = NativeProfile.builder()) {
            var groundKeys = new ArrayList<String>(groundCount);
            for (var move : BoundProfileBuilder.capture(ground.moves(), groundCount))
                groundKeys.add(models.add(move, OptionalDouble.empty()));
            var volumeKeys = new ArrayList<String>(volumeCount);
            for (var move : BoundProfileBuilder.capture(volume.moves(), volumeCount))
                volumeKeys.add(models.add(move.movement(),
                                          OptionalDouble.of(move.maximumControlAcceleration())));
            var out = models.add(departure.transfer(), OptionalDouble.empty());
            var in = models.add(arrival.transfer(), OptionalDouble.empty());
            if (models.entries.size() != total)
                throw ProfileOpenings.failed(Status.INVALID, models.work, null);
            builder.movements(models.entries, models.keys)
                .routing(settings.strategy())
                .execution(new PreparationSettings(settings.positionError(),
                                                   settings.velocityError(), settings.timeError(),
                                                   settings.maximumStep()))
                .limits(new Limits(caps.searchStates(), caps.queueEntries(), caps.searchBytes(),
                                   caps.pathBytes(), caps.checkBytes(), caps.sequencePhases(),
                                   caps.sequenceScratchBytes(), caps.sequenceBytes(),
                                   caps.samplingBytes()));
            if (smoothing != null)
                builder.smoothing(smoothing);
            var profileCaps =
                new SetupLimits(caps.work() - models.work, caps.inputBytes(), total,
                                caps.inputBytes(), caps.inputBytes(), caps.inputBytes());
            NavigationProfile profile;
            try {
                profile = builder.resolve(revision, revision, profileCaps);
            } catch (NavigationPlan.PlanningException failure) {
                throw ProfileOpenings.failed(failure.report().status(),
                                             models.work + failure.report().work(),
                                             failure.getCause());
            }
            try (profile; var setup = new ProfileOpenings.Setup(NativeProfile.nativeValue(profile),
                                                                caps.work(), caps.inputBytes())) {
                setup.spent = models.work + profile.setupWork();
                var attempt = new MixedRequest.Attempt(
                    new GroundRequest.Attempt(ground.world(), revision, ground.body(),
                                              ground.mesh(), ground.gravity(), ground.start(),
                                              ground.goal()),
                    new GroundSource(settings.edgeSpacing(), settings.projectionDistance(),
                                     caps.sourceStates(), caps.sourceBytes()),
                    GroundRequest.AttemptLimits.from(caps),
                    new MixedRequest.VolumeGeometry(
                        volume.domain(), BoundProfileBuilder.capture(volume.variants(), variants),
                        volume.temporaryBytes(), volume.retainedBytes(), volume.cells(),
                        volume.sourceBytes(), volume.sourceScratchBytes(),
                        volume.proposalsPerState()),
                    port(departure, out), port(arrival, in), groundKeys, volumeKeys);
                return ProfileOpenings.openMixed(setup, attempt, host, classifier, frame, null,
                                                 true);
            }
        }
    }

    private static void preflight(GroundRequest.Limits caps, int ground, int volume, int triangles,
                                  int variants, long total, long frameWork) {
        if (ground <= 0 || volume <= 0 || triangles <= 0 || variants <= 0)
            throw ProfileOpenings.failed(Status.INVALID, 0, null);
        var controls = NativeContext.controls();
        long triangleBytes = triangles * NativeGroundMesh.controls().triangleBytes();
        long variantBytes = variants * controls.variantBytes();
        long wire = triangleBytes + variantBytes + ground * MOVE_BYTES +
                    volume * (MOVE_BYTES + Double.BYTES) + TRANSFERS * PORT_BYTES +
                    frameWork * FRAME_BYTES;
        long referenceBytes = NativeProfile.controls().movementInputBytes() + ORDINAL_BYTES +
                              3 * controls.keyBytes() + Long.BYTES;
        long conversion = triangleBytes + variantBytes + total * referenceBytes +
                          TRANSFERS * (2 * controls.portBytes() + controls.transferBytes());
        // N movement declarations, T triangles and V variants: O(1) admission
        // before list access. Each count is at most a Java list width; only
        // fixed x64 record strides enter these sums.
        if (total > Math.min(caps.movementChoices(), Integer.MAX_VALUE) ||
            Math.max(wire, conversion) > caps.inputBytes())
            throw ProfileOpenings.failed(Status.MEMORY_LIMIT, 0, null);
        if (triangles + (long)variants + total + frameWork > caps.work())
            throw ProfileOpenings.failed(Status.WORK_LIMIT, 0, null);
    }

    private static boolean nonnegative(double value) {
        return Double.isFinite(value) && value >= 0;
    }
    private static boolean supported(State state, boolean ground) {
        return ProfileOpenings.validAnchor(state) && state.support().isPresent() == ground;
    }
    private static boolean valid(MixedRequest.Port port) {
        return port != null && supported(port.ground(), true) && supported(port.volume(), false) &&
            port.transfer() != null && Double.isFinite(port.transfer().duration()) &&
            port.transfer().duration() > 0 &&
            port.transfer().duration() <= port.transfer().maximumDuration();
    }
    private static MixedRequest.ProfilePort port(MixedRequest.Port port, String key) {
        return new MixedRequest.ProfilePort(port.ground(), port.volume(), key,
                                            port.transfer().duration());
    }

    private record Captured(MovementDescription description, NativeModel model) {}
    private static boolean sameDescription(MovementDescription first, MovementDescription second) {
        // The native declaration compares numeric fields by value, including signed zero.
        var acceleration = first.maximumControlAcceleration();
        var expected = second.maximumControlAcceleration();
        return first.maximumSpeed() == second.maximumSpeed() &&
            first.maximumAcceleration() == second.maximumAcceleration() &&
            first.maximumRange() == second.maximumRange() &&
            first.maximumDuration() == second.maximumDuration() &&
            first.costPerSecond() == second.costPerSecond() &&
            first.fixedCost() == second.fixedCost() && first.priority() == second.priority() &&
            first.metric() == second.metric() && first.contact() == second.contact() &&
            first.endpoints() == second.endpoints() &&
            acceleration.isPresent() == expected.isPresent() &&
            (acceleration.isEmpty() || acceleration.getAsDouble() == expected.getAsDouble());
    }
    private static final class Models implements AutoCloseable {
        final List<HostedMove> entries;
        final List<String> keys;
        final TreeMap<Revision, Captured> captured;
        final long maximumWork;
        final long controls = NativeModel.controls().peerBytes();
        long work;
        Models(int count, long maximumWork, long work) {
            entries = new ArrayList<>(count);
            keys = new ArrayList<>(count);
            this.maximumWork = maximumWork;
            this.work = work;
            captured = new TreeMap<>((first, second) -> {
                spend();
                int identity = Long.compareUnsigned(first.identity(), second.identity());
                return identity == 0 ? Long.compareUnsigned(first.revision(), second.revision())
                                     : identity;
            });
        }
        private void spend() {
            if (work == maximumWork)
                throw ProfileOpenings.failed(Status.WORK_LIMIT, work, null);
            ++work;
        }
        String add(CubicMovement movement, OptionalDouble acceleration) {
            spend();
            var revision = movement.model();
            var description =
                MovementValues.description(movement, acceleration, false, Optional.empty());
            // N declarations: O(N log N) bounded, charged revision lookups,
            // O(N) temporary references and one native model per distinct
            // revision. Catalogue ordering and VM allocator costs are separate.
            var entry = captured.get(revision);
            if (entry == null) {
                var built =
                    NativeModel.declared(revision, description, null,
                                         new NativeModel.CreationLimits(Long.MAX_VALUE, controls, 0,
                                                                        maximumWork - work));
                work += built.info().work();
                var model = (NativeModel)built.model().orElseThrow(
                    () -> ProfileOpenings.failed(built.status(), work, null));
                try {
                    entry = new Captured(description, model);
                    captured.put(revision, entry);
                } catch (RuntimeException | Error failure) {
                    model.close();
                    throw failure;
                }
            } else if (!sameDescription(entry.description(), description)) {
                throw ProfileOpenings.failed(Status.INVALID, work, null);
            }
            var key = Integer.toString(entries.size());
            entries.add(new HostedMove(key, entry.model(), movement.generationDistance(),
                                       movement.duration()));
            keys.add(key);
            return key;
        }
        @Override
        public void close() {
            for (var entry : captured.values())
                entry.model().close();
        }
    }
}
