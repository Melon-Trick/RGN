// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.OptionalDouble;
import rgn.GroundExecution.Observation;
import rgn.GroundPlanner.HostCallbacks;
import rgn.GroundPlanner.Phase;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Report;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.Steering.Displacement;
import rgn.Steering.FacingObservation;
import rgn.Steering.FacingSettings;
import rgn.Steering.PredictionSettings;
import rgn.Steering.RangeSettings;
import rgn.Steering.Target;
import rgn.SteeringPhase.Endpoint;
import rgn.SteeringPhase.Locomotion;
import rgn.SteeringPhase.Proof;
import rgn.SteeringPhase.Trajectory;
import rgn.internal.ffm.RgnFollowingObservation;
import rgn.internal.ffm.RgnFollowingAvoidanceSettings;
import rgn.internal.ffm.RgnFollowingPoseRequest;
import rgn.internal.ffm.RgnAvoidingFollowingOptions;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationOptions;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnObserveFollowing;
import rgn.internal.ffm.RgnOrientedFollowingAxes;
import rgn.internal.ffm.RgnOrientedFollowingHost;
import rgn.internal.ffm.RgnOrientedFollowingOptions;
import rgn.internal.ffm.RgnResolveFollowingPhase;
import rgn.internal.ffm.RgnSampleFollowingPose;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnSteeringDisplacement;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringRangeSettings;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Host observations and full-body proof for native guide following with an angular axis. */
public final class OrientedFollowing {
    public enum FacingTarget { TRANSLATION, INDEPENDENT }

    /** Null keys and settings disable the corresponding optional axes or capabilities. */
    public record Axes(String radial, String tangential, String facing, FacingTarget facingTarget,
                       Vec3 tangentNormal, Vec3 facingNormal, Vec3 reversalAxis,
                       PredictionSettings prediction, RangeSettings range,
                       OptionalDouble tangentialSpeed, FacingSettings angular) {}

    public record Avoidance(double trackingError, long maximumNeighbors, int maximumSubdivision) {
        public Avoidance {
            if (maximumNeighbors < 0 || maximumSubdivision < 0) {
                throw new IllegalArgumentException("Following avoidance limits must be nonnegative");
            }
        }
    }

    /** A null linear strategy and empty weights select the guide's original translation without avoidance. */
    public record Options(NavigationOptions common, Axes axes, Revision frame, Host host, PoseSampler pose,
                          Avoidance avoidance) {
        public Options(NavigationOptions common, Axes axes, Revision frame, Host host, PoseSampler pose) {
            this(common, axes, frame, host, pose, null);
        }

        public Options {
            Objects.requireNonNull(common.following());
            Objects.requireNonNull(axes);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(host);
            Objects.requireNonNull(pose);
        }
    }

    /** All fields describe a single observed body, source, version and frame. */
    public record Snapshot(long body, Revision source, long version, FacingObservation facing,
                           Target translationTarget, Target facingTarget, Displacement prediction) {}

    public record Observed(Status status, Snapshot snapshot, long work) {}

    public interface Host {
        Observed observe(Observation body, long availableWork);
        Endpoint resolve(Locomotion input, State guideEndpoint, long availableWork);
        Proof validate(Locomotion input, Phase phase, Trajectory trajectory, long availableWork);
    }

    public record PoseRequest(Revision model, State initial, State terminal, long body, double duration) {}

    public record PoseSample(Status status, long hostState, long work) {}

    /** Pure replay of a model revision at phase-local time. Return the exact endpoint identities. */
    @FunctionalInterface
    public interface PoseSampler {
        PoseSample sample(PoseRequest request, double time, long availableWork);
    }

    private OrientedFollowing() {}

    static MemorySegment write(Arena call, Arena lifetime, HostCallbacks callbacks, Options options) {
        var settings = options.common().following();
        var limits = settings.limits();
        var wire = new SteeringWire(call, limits.maximumWireBytes(), limits.maximumKeyBytes());
        try {
            MemorySegment output;
            MemorySegment oriented;
            if (options.avoidance() == null) {
                output = RgnOrientedFollowingOptions.allocate(wire);
                oriented = output;
            } else {
                output = RgnAvoidingFollowingOptions.allocate(wire);
                oriented = RgnAvoidingFollowingOptions.oriented(output);
                var avoidance = RgnAvoidingFollowingOptions.avoidance(output);
                RgnFollowingAvoidanceSettings.trackingError(avoidance, options.avoidance().trackingError());
                RgnFollowingAvoidanceSettings.maximumNeighbors(avoidance, options.avoidance().maximumNeighbors());
                RgnFollowingAvoidanceSettings.maximumSubdivision(avoidance, options.avoidance().maximumSubdivision());
            }
            var common = RgnOrientedFollowingOptions.common(oriented);
            NavigationOptions.writeSmoothing(common, call, options.common());
            RgnNavigationOptions.following(common, PathFollowing.write(wire, settings, true));
            writeAxes(RgnOrientedFollowingOptions.axes(oriented), wire, options.axes());
            var scratch = new SteeringWire(lifetime, limits.maximumWireBytes() - wire.used(), 0);
            writeHost(RgnOrientedFollowingOptions.live(oriented), lifetime, scratch, callbacks, options);
            return output;
        } catch (SteeringWire.Failure failure) {
            throw new PlanningException(new Report(failure.status, 0, 0, 0, 0), null);
        }
    }

    private static void writeAxes(MemorySegment output, SteeringWire wire, Axes value) {
        wire.writeKey(RgnOrientedFollowingAxes.radial(output), value.radial(), false);
        wire.writeKey(RgnOrientedFollowingAxes.tangential(output), value.tangential(), false);
        wire.writeKey(RgnOrientedFollowingAxes.facing(output), value.facing(), true);
        RgnOrientedFollowingAxes.facingTarget(output, switch (value.facingTarget()) {
            case TRANSLATION -> RgnNative.rgnFollowingFaceTranslation();
            case INDEPENDENT -> RgnNative.rgnFollowingFaceIndependent();
        });
        if (value.tangentNormal() != null) {
            RgnOrientedFollowingAxes.tangentNormal(output, wire.vector(value.tangentNormal()));
        }
        if (value.facingNormal() != null) {
            RgnOrientedFollowingAxes.facingNormal(output, wire.vector(value.facingNormal()));
        }
        if (value.reversalAxis() != null) {
            RgnOrientedFollowingAxes.reversalAxis(output, wire.vector(value.reversalAxis()));
        }
        if (value.prediction() != null) {
            RgnOrientedFollowingAxes.prediction(output, wire.predictionSettings(value.prediction()));
        }
        if (value.range() != null) {
            var range = RgnSteeringRangeSettings.allocate(wire);
            RgnSteeringRangeSettings.minimumDistance(range, value.range().minimumDistance());
            RgnSteeringRangeSettings.preferredDistance(range, value.range().preferredDistance());
            RgnSteeringRangeSettings.maximumDistance(range, value.range().maximumDistance());
            RgnSteeringRangeSettings.responseTime(range, value.range().responseTime());
            RgnOrientedFollowingAxes.range(output, range);
        }
        RgnOrientedFollowingAxes.tangentialSpeed(output, wire.optionalScalar(value.tangentialSpeed()));
        var angular = RgnOrientedFollowingAxes.angular(output);
        RgnSteeringFacingSettings.responseTime(angular, value.angular().responseTime());
        RgnSteeringFacingSettings.maximumSpeed(angular, value.angular().maximumSpeed());
        RgnSteeringFacingSettings.maximumAcceleration(angular, value.angular().maximumAcceleration());
    }

    private static void writeHost(MemorySegment output, Arena lifetime, SteeringWire scratch,
                                  HostCallbacks callbacks, Options options) {
        var host = options.host();
        var poseSampler = options.pose();
        GroundWire.write(RgnOrientedFollowingHost.frame(output), options.frame());
        RgnOrientedFollowingHost.observe(output, RgnObserveFollowing.allocate((user, body, target, available, work) -> {
            try {
                var result = host.observe(ExecutionWire.observation(body.reinterpret(RgnObservation.sizeof())), available);
                if (result.status() == Status.READY) {
                    writeSnapshot(target.reinterpret(RgnFollowingObservation.sizeof()), result.snapshot());
                }
                return HostCallbacks.outcome(result.status(), result.work(), available, work);
            } catch (Throwable failure) {
                return callbacks.failed(failure);
            }
        }, lifetime));
        RgnOrientedFollowingHost.resolve(output, RgnResolveFollowingPhase.allocate(
            (user, input, guide, endpoint, available, work) -> {
                try {
                    var result = host.resolve(SteeringPhase.readLocomotion(input),
                        GroundWire.state(guide.reinterpret(RgnState.sizeof())), available);
                    if (result.status() == Status.READY) {
                        GroundWire.write(endpoint.reinterpret(RgnState.sizeof()), result.state());
                    }
                    return HostCallbacks.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, lifetime));
        RgnOrientedFollowingHost.validate(output,
            SteeringPhase.retainedValidator(lifetime, scratch, callbacks, host::validate));
        RgnOrientedFollowingHost.samplePose(output, RgnSampleFollowingPose.allocate(
            (user, input, time, pose, available, work) -> {
                try {
                    var result = poseSampler.sample(readPoseRequest(input), time, available);
                    if (result.status() == Status.READY) {
                        pose.reinterpret(JAVA_LONG.byteSize()).set(JAVA_LONG, 0, result.hostState());
                    }
                    return HostCallbacks.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, lifetime));
    }

    private static PoseRequest readPoseRequest(MemorySegment input) {
        var value = input.reinterpret(RgnFollowingPoseRequest.sizeof());
        return new PoseRequest(GroundWire.revision(RgnFollowingPoseRequest.model(value)),
            GroundWire.state(RgnFollowingPoseRequest.initial(value)),
            GroundWire.state(RgnFollowingPoseRequest.terminal(value)),
            RgnFollowingPoseRequest.body(value), RgnFollowingPoseRequest.duration(value));
    }

    private static void writeSnapshot(MemorySegment output, Snapshot value) {
        RgnFollowingObservation.body(output, value.body());
        RgnFollowingObservation.version(output, value.version());
        GroundWire.write(RgnFollowingObservation.source(output), value.source());
        var facing = value.facing();
        GroundWire.write(RgnFollowingObservation.forward(output), facing.forward());
        GroundWire.write(RgnFollowingObservation.angularVelocity(output), facing.angularVelocity());
        SteeringWire.writeEpoch(RgnFollowingObservation.epoch(output), facing.epoch());
        if (facing.upHint() != null) {
            RgnFollowingObservation.hasUpHint(output, 1);
            GroundWire.write(RgnFollowingObservation.upHint(output), facing.upHint());
        }
        SteeringWire.writeOwnedTarget(RgnFollowingObservation.target(output), value.translationTarget());
        if (value.facingTarget() != null) {
            RgnFollowingObservation.hasFacingTarget(output, 1);
            SteeringWire.writeOwnedTarget(RgnFollowingObservation.facingTarget(output), value.facingTarget());
        }
        if (value.prediction() != null) {
            var prediction = RgnFollowingObservation.prediction(output);
            RgnFollowingObservation.hasPrediction(output, 1);
            GroundWire.write(RgnSteeringDisplacement.displacement(prediction), value.prediction().displacement());
            RgnSteeringDisplacement.horizon(prediction, value.prediction().horizon());
            SteeringWire.writeEpoch(RgnSteeringDisplacement.epoch(prediction), value.prediction().epoch());
        }
    }
}
