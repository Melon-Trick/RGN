// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.following;

import java.lang.foreign.Arena;
import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.MemorySegment;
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
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.internal.transport.following.FollowingWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.internal.transport.steering.NativeSteeringPhase;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.OrientedFollowing.Avoidance;
import rgn.motion.following.OrientedFollowing.Axes;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.Host;
import rgn.motion.following.OrientedFollowing.Options;
import rgn.motion.following.OrientedFollowing.Policy;
import rgn.motion.following.OrientedFollowing.PoseRequest;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.motion.following.OrientedFollowing.Snapshot;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.support.Revision;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_LONG;

public final class OrientedFollowingWire {
    private OrientedFollowingWire() {}

    public static MemorySegment write(Arena call, Arena lifetime, HostCallbacks callbacks,
                                      Options options) {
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
            NavigationOptionsWire.writeSmoothing(common, call, options.common());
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

    public record ProfileWire(MemorySegment common, MemorySegment orientation) {}

    public static ProfileWire writeProfile(SegmentAllocator call, Policy policy,
                                           PlanSmoothing.Settings smoothing) {
        var limits = policy.following().limits();
        var wire = new SteeringWire(call, limits.maximumWireBytes(), limits.maximumKeyBytes());
        var common = RgnNavigationOptions.allocate(wire);
        NavigationOptionsWire.writeSmoothing(common, call, new NavigationOptions(smoothing, null));
        RgnNavigationOptions.following(common, FollowingWire.write(wire, policy.following(), true));
        var output = RgnProfileOrientation.allocate(wire);
        GeometryWire.write(RgnProfileOrientation.frame(output), policy.frame());
        writeAxes(RgnProfileOrientation.axes(output), wire, policy.axes());
        if (policy.avoidance() != null) {
            var avoidance = RgnFollowingAvoidanceSettings.allocate(wire);
            writeAvoidance(avoidance, policy.avoidance());
            RgnProfileOrientation.avoidance(output, avoidance);
        }
        return new ProfileWire(common, output);
    }

    public static MemorySegment writeBinding(SegmentAllocator call, Arena lifetime,
                                             HostCallbacks callbacks, Binding binding) {
        if (binding == null) {
            return MemorySegment.NULL;
        }
        try {
            var wire = new SteeringWire(call, binding.maximumWireBytes(), 0);
            var output = RgnOrientedFollowingHost.allocate(wire);
            var scratch = new SteeringWire(lifetime, binding.maximumWireBytes() - wire.used(), 0);
            writeHost(output, lifetime, scratch, callbacks, binding.frame(), binding.host(),
                      binding.pose());
            return output;
        } catch (SteeringWire.Failure failure) {
            throw new PlanningException(new Report(failure.status, 0, 0, 0, 0), null);
        }
    }

    public static MemorySegment writeSessionBinding(Arena call, Arena lifetime, Arena snapshot,
                                                    HostCallbacks callbacks,
                                                    SessionBinding binding) {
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

    public static void writeSnapshotPose(MemorySegment output, Arena lifetime,
                                         HostCallbacks callbacks, PoseSampler sampler) {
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
            RgnOrientedFollowingAxes.prediction(output,
                                                wire.predictionSettings(value.prediction()));
        }
        if (value.range() != null) {
            var range = RgnSteeringRangeSettings.allocate(wire);
            RgnSteeringRangeSettings.minimumDistance(range, value.range().minimumDistance());
            RgnSteeringRangeSettings.preferredDistance(range, value.range().preferredDistance());
            RgnSteeringRangeSettings.maximumDistance(range, value.range().maximumDistance());
            RgnSteeringRangeSettings.responseTime(range, value.range().responseTime());
            RgnOrientedFollowingAxes.range(output, range);
        }
        RgnOrientedFollowingAxes.tangentialSpeed(output,
                                                 wire.optionalScalar(value.tangentialSpeed()));
        var angular = RgnOrientedFollowingAxes.angular(output);
        RgnSteeringFacingSettings.responseTime(angular, value.angular().responseTime());
        RgnSteeringFacingSettings.maximumSpeed(angular, value.angular().maximumSpeed());
        RgnSteeringFacingSettings.maximumAcceleration(angular,
                                                      value.angular().maximumAcceleration());
    }

    private static void writeHost(MemorySegment output, Arena lifetime, SteeringWire scratch,
                                  HostCallbacks callbacks, Revision frame, Host host,
                                  PoseSampler poseSampler) {
        GeometryWire.write(RgnOrientedFollowingHost.frame(output), frame);
        RgnOrientedFollowingHost.observe(
            output, RgnObserveFollowing.allocate((user, body, target, available, work) -> {
                try {
                    var result = host.observe(
                        ExecutionWire.observation(body.reinterpret(RgnObservation.sizeof())),
                        available);
                    if (result.status() == Status.READY) {
                        writeSnapshot(target.reinterpret(RgnFollowingObservation.sizeof()),
                                      result.snapshot());
                    }
                    return CallbackStatus.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, lifetime));
        RgnOrientedFollowingHost.resolve(
            output,
            RgnResolveFollowingPhase.allocate((user, input, guide, endpoint, available, work) -> {
                try {
                    var result = host.resolve(
                        NativeSteeringPhase.readLocomotion(input),
                        GeometryWire.state(guide.reinterpret(RgnState.sizeof())), available);
                    if (result.status() == Status.READY) {
                        GeometryWire.write(endpoint.reinterpret(RgnState.sizeof()), result.state());
                    }
                    return CallbackStatus.outcome(result.status(), result.work(), available, work);
                } catch (Throwable failure) {
                    return callbacks.failed(failure);
                }
            }, lifetime));
        RgnOrientedFollowingHost.validate(
            output,
            NativeSteeringPhase.retainedValidator(lifetime, scratch, callbacks, host::validate));
        RgnOrientedFollowingHost.samplePose(output, poseCallback(lifetime, callbacks, poseSampler));
    }

    private static MemorySegment poseCallback(Arena lifetime, HostCallbacks callbacks,
                                              PoseSampler sampler) {
        return RgnSampleFollowingPose.allocate((user, input, time, pose, available, work) -> {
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
        return new PoseRequest(GeometryWire.revision(RgnFollowingPoseRequest.model(value)),
                               GeometryWire.state(RgnFollowingPoseRequest.initial(value)),
                               GeometryWire.state(RgnFollowingPoseRequest.terminal(value)),
                               RgnFollowingPoseRequest.body(value),
                               RgnFollowingPoseRequest.duration(value));
    }

    private static void writeSnapshot(MemorySegment output, Snapshot value) {
        RgnFollowingObservation.body(output, value.body());
        RgnFollowingObservation.version(output, value.version());
        GeometryWire.write(RgnFollowingObservation.source(output), value.source());
        var facing = value.facing();
        GeometryWire.write(RgnFollowingObservation.forward(output), facing.forward());
        GeometryWire.write(RgnFollowingObservation.angularVelocity(output),
                           facing.angularVelocity());
        SteeringWire.writeEpoch(RgnFollowingObservation.epoch(output), facing.epoch());
        if (facing.upHint() != null) {
            RgnFollowingObservation.hasUpHint(output, 1);
            GeometryWire.write(RgnFollowingObservation.upHint(output), facing.upHint());
        }
        SteeringWire.writeOwnedTarget(RgnFollowingObservation.target(output),
                                      value.translationTarget());
        if (value.facingTarget() != null) {
            RgnFollowingObservation.hasFacingTarget(output, 1);
            SteeringWire.writeOwnedTarget(RgnFollowingObservation.facingTarget(output),
                                          value.facingTarget());
        }
        if (value.prediction() != null) {
            var prediction = RgnFollowingObservation.prediction(output);
            RgnFollowingObservation.hasPrediction(output, 1);
            GeometryWire.write(RgnSteeringDisplacement.displacement(prediction),
                               value.prediction().displacement());
            RgnSteeringDisplacement.horizon(prediction, value.prediction().horizon());
            SteeringWire.writeEpoch(RgnSteeringDisplacement.epoch(prediction),
                                    value.prediction().epoch());
        }
    }
}
