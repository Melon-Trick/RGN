// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.OptionalDouble;
import rgn.SteeringPhase.Endpoint;
import rgn.SteeringPhase.Locomotion;
import rgn.SteeringPhase.Proof;
import rgn.SteeringPhase.Trajectory;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnAvoidingFollowingOptions;
import rgn.internal.ffm.RgnFollowingAvoidanceSettings;
import rgn.internal.ffm.RgnFollowingObservation;
import rgn.internal.ffm.RgnFollowingPoseRequest;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationOptions;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnObserveFollowing;
import rgn.internal.ffm.RgnOrientedFollowingAxes;
import rgn.internal.ffm.RgnOrientedFollowingHost;
import rgn.internal.ffm.RgnOrientedFollowingOptions;
import rgn.internal.ffm.RgnProfileOrientation;
import rgn.internal.ffm.RgnProfileSessionOrientation;
import rgn.internal.ffm.RgnResolveFollowingPhase;
import rgn.internal.ffm.RgnSampleFollowingPose;
import rgn.internal.ffm.RgnSnapshotPoseHost;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnSteeringDisplacement;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringRangeSettings;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.internal.transport.following.FollowingWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering.Displacement;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.FacingSettings;
import rgn.motion.steering.Steering.PredictionSettings;
import rgn.motion.steering.Steering.RangeSettings;
import rgn.motion.steering.Steering.Target;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.support.Revision;
import rgn.support.Status;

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

    /** Shareable steering settings. The frame identifies their coordinate system. */
    public record Policy(PathFollowing.Settings following, Axes axes, Revision frame, Avoidance avoidance) {
        public Policy {
            Objects.requireNonNull(following);
            Objects.requireNonNull(axes);
            Objects.requireNonNull(frame);
        }
    }

    /** Callbacks belong to one static world's revision and one open plan. */
    public record Binding(Revision frame, Host host, PoseSampler pose, long maximumWireBytes) {
        public Binding {
            Objects.requireNonNull(frame);
            Objects.requireNonNull(host);
            Objects.requireNonNull(pose);
            if (maximumWireBytes < 0) {
                throw new IllegalArgumentException("Following callback budget must be nonnegative");
            }
        }
    }

    /** All fields describe a single observed body, source, version and frame. */
    public record Snapshot(long body, Revision source, long version, FacingObservation facing,
                           Target translationTarget, Target facingTarget, Displacement prediction) {}

    public record Observed(Status status, Snapshot snapshot, long work) {}

    public interface Host {
        Observed observe(Observation body, long availableWork);
        Endpoint resolve(Locomotion input, State guideEndpoint, long availableWork);
        Proof validate(Locomotion input, MovementPhase phase, Trajectory trajectory, long availableWork);
    }

    public record PoseRequest(Revision model, State initial, State terminal, long body, double duration) {}

    public record PoseSample(Status status, long hostState, long work) {}

    /** Pure replay of a model revision at phase-local time. Return the exact endpoint identities. */
    @FunctionalInterface
    public interface PoseSampler {
        PoseSample sample(PoseRequest request, double time, long availableWork);
    }

    /** Live following and the initial planning snapshot have separate callback lifetimes. */
    public record SessionBinding(Binding live, PoseSampler snapshot) {
        public SessionBinding {
            Objects.requireNonNull(live);
            Objects.requireNonNull(snapshot);
        }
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
                writeAvoidance(avoidance, options.avoidance());
            }
            var common = RgnOrientedFollowingOptions.common(oriented);
            NavigationOptions.writeSmoothing(common, call, options.common());
            RgnNavigationOptions.following(common, FollowingWire.write(wire, settings, true));
            writeAxes(RgnOrientedFollowingOptions.axes(oriented), wire, options.axes());
            var scratch = new SteeringWire(lifetime, limits.maximumWireBytes() - wire.used(), 0);
            writeHost(RgnOrientedFollowingOptions.live(oriented), lifetime, scratch, callbacks,
                options.frame(), options.host(), options.pose());
            return output;
        } catch (SteeringWire.Failure failure) {
            throw new PlanningException(new Report(failure.status, 0, 0, 0, 0), null);
        }
    }

    record ProfileWire(MemorySegment common, MemorySegment orientation) {}

    static ProfileWire writeProfile(Arena call, Policy policy, PlanSmoothing.Settings smoothing) {
        var limits = policy.following().limits();
        var wire = new SteeringWire(call, limits.maximumWireBytes(), limits.maximumKeyBytes());
        var common = RgnNavigationOptions.allocate(wire);
        NavigationOptions.writeSmoothing(common, call, new NavigationOptions(smoothing, null));
        RgnNavigationOptions.following(common, FollowingWire.write(wire, policy.following(), true));
        var output = RgnProfileOrientation.allocate(wire);
        GroundWire.write(RgnProfileOrientation.frame(output), policy.frame());
        writeAxes(RgnProfileOrientation.axes(output), wire, policy.axes());
        if (policy.avoidance() != null) {
            var avoidance = RgnFollowingAvoidanceSettings.allocate(wire);
            writeAvoidance(avoidance, policy.avoidance());
            RgnProfileOrientation.avoidance(output, avoidance);
        }
        return new ProfileWire(common, output);
    }

    static MemorySegment writeBinding(Arena call, Arena lifetime, HostCallbacks callbacks, Binding binding) {
        if (binding == null) {
            return MemorySegment.NULL;
        }
        try {
            var wire = new SteeringWire(call, binding.maximumWireBytes(), 0);
            var output = RgnOrientedFollowingHost.allocate(wire);
            var scratch = new SteeringWire(lifetime, binding.maximumWireBytes() - wire.used(), 0);
            writeHost(output, lifetime, scratch, callbacks, binding.frame(), binding.host(), binding.pose());
            return output;
        } catch (SteeringWire.Failure failure) {
            throw new PlanningException(new Report(failure.status, 0, 0, 0, 0), null);
        }
    }

    static MemorySegment writeSessionBinding(Arena call, Arena lifetime, Arena snapshot,
                                             HostCallbacks callbacks, SessionBinding binding) {
        if (binding == null) {
            return MemorySegment.NULL;
        }
        var live = binding.live();
        try {
            var wire = new SteeringWire(call, live.maximumWireBytes(), 0);
            var output = RgnProfileSessionOrientation.allocate(wire);
            var scratch = new SteeringWire(lifetime, live.maximumWireBytes() - wire.used(), 0);
            writeHost(RgnProfileSessionOrientation.live(output), lifetime, scratch, callbacks,
                live.frame(), live.host(), live.pose());
            writeSnapshotPose(RgnProfileSessionOrientation.snapshot(output), snapshot, callbacks,
                binding.snapshot());
            return output;
        } catch (SteeringWire.Failure failure) {
            throw new PlanningException(new Report(failure.status, 0, 0, 0, 0), null);
        }
    }

    static void writeSnapshotPose(MemorySegment output, Arena lifetime, HostCallbacks callbacks,
                                  PoseSampler sampler) {
        RgnSnapshotPoseHost.sample(output, poseCallback(lifetime, callbacks, sampler));
    }

    private static void writeAvoidance(MemorySegment output, Avoidance value) {
        RgnFollowingAvoidanceSettings.trackingError(output, value.trackingError());
        RgnFollowingAvoidanceSettings.maximumNeighbors(output, value.maximumNeighbors());
        RgnFollowingAvoidanceSettings.maximumSubdivision(output, value.maximumSubdivision());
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
                                  HostCallbacks callbacks, Revision frame, Host host, PoseSampler poseSampler) {
        GroundWire.write(RgnOrientedFollowingHost.frame(output), frame);
        RgnOrientedFollowingHost.observe(output, RgnObserveFollowing.allocate((user, body, target, available, work) -> {
            try {
                var result = host.observe(ExecutionWire.observation(body.reinterpret(RgnObservation.sizeof())), available);
                if (result.status() == Status.READY) {
                    writeSnapshot(target.reinterpret(RgnFollowingObservation.sizeof()), result.snapshot());
                }
                return CallbackStatus.outcome(result.status(), result.work(), available, work);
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
                    return CallbackStatus.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, lifetime));
        RgnOrientedFollowingHost.validate(output,
            SteeringPhase.retainedValidator(lifetime, scratch, callbacks, host::validate));
        RgnOrientedFollowingHost.samplePose(output, poseCallback(lifetime, callbacks, poseSampler));
    }

    private static MemorySegment poseCallback(Arena lifetime, HostCallbacks callbacks, PoseSampler sampler) {
        return RgnSampleFollowingPose.allocate(
            (user, input, time, pose, available, work) -> {
                try {
                    var result = sampler.sample(readPoseRequest(input), time, available);
                    if (result.status() == Status.READY) {
                        pose.reinterpret(JAVA_LONG.byteSize()).set(JAVA_LONG, 0, result.hostState());
                    }
                    return CallbackStatus.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, lifetime);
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
