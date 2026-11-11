// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.OptionalDouble;
import java.util.function.Consumer;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringAlgorithmDrive;
import rgn.internal.ffm.RgnSteeringAlgorithmInput;
import rgn.internal.ffm.RgnSteeringAlgorithmPlane;
import rgn.internal.ffm.RgnSteeringAlgorithmResult;
import rgn.internal.ffm.RgnSteeringAlgorithmSettings;
import rgn.internal.ffm.RgnSteeringAngularVelocity;
import rgn.internal.ffm.RgnSteeringDirectedAcceleration;
import rgn.internal.ffm.RgnSteeringDirection;
import rgn.internal.ffm.RgnSteeringDisplacement;
import rgn.internal.ffm.RgnSteeringDriveValue;
import rgn.internal.ffm.RgnSteeringEllipse;
import rgn.internal.ffm.RgnSteeringEpoch;
import rgn.internal.ffm.RgnSteeringFacingObservation;
import rgn.internal.ffm.RgnSteeringFacingSettings;
import rgn.internal.ffm.RgnSteeringFrame;
import rgn.internal.ffm.RgnSteeringLead;
import rgn.internal.ffm.RgnSteeringPredictionSettings;
import rgn.internal.ffm.RgnSteeringRadiusProgram;
import rgn.internal.ffm.RgnSteeringRangeSettings;
import rgn.internal.ffm.RgnSteeringSpringSettings;
import rgn.internal.ffm.RgnSteeringTarget;
import rgn.internal.ffm.RgnSteeringTargetMotion;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringRegistry.RegistryException;
import rgn.support.Status;

/** Scoped callback decoding and access to the existing native work context. */
public final class SteeringAlgorithmWire implements SteeringAlgorithm.Context {
    private final Thread owner = Thread.currentThread();
    private final Arena arena;
    private final long token, maximumBytes;
    private final MemorySegment remaining, allocation;
    private long used;

    private SteeringAlgorithmWire(Arena arena, long token, long maximumBytes) {
        this.arena = arena;
        this.token = token;
        this.maximumBytes = maximumBytes;
        charge(ValueLayout.JAVA_LONG.byteSize() + ValueLayout.ADDRESS.byteSize());
        remaining = arena.allocate(ValueLayout.JAVA_LONG);
        allocation = arena.allocate(ValueLayout.ADDRESS);
    }

    /** Fixed metadata: O(1) reads/owned snapshot and two reused technical slots.
     * Counts visited layout bytes before reads. VM objects, host calculations,
     * native scratch allocation and allocator costs have separate contracts.
     */
    public static int invoke(SteeringAlgorithm algorithm, SteeringAlgorithm.Validator validator,
                             boolean validation, MemorySegment input, MemorySegment settings,
                             long token, MemorySegment output, long maximumBytes,
                             Consumer<Throwable> failure) {
        try (var arena = Arena.ofConfined()) {
            var wire = new SteeringAlgorithmWire(arena, token, maximumBytes);
            var target = wire.view(output, RgnSteeringAlgorithmResult.sizeof());
            var observed = wire.input(wire.view(input, RgnSteeringAlgorithmInput.sizeof()));
            var limits = wire.settings(wire.view(settings, RgnSteeringAlgorithmSettings.sizeof()));
            if (validation) {
                var result = validator.validate(observed, limits, wire);
                RgnSteeringAlgorithmResult.issue(target, SteeringWire.issue(result.issue()));
                return NativeStatus.encode(result.status());
            }
            var result = algorithm.calculate(observed, limits, wire);
            RgnSteeringAlgorithmResult.issue(target, SteeringWire.issue(result.issue()));
            if (result.velocity().isPresent()) {
                GeometryWire.write(RgnSteeringAlgorithmResult.velocity(target),
                                   result.velocity().get());
                RgnSteeringAlgorithmResult.hasVelocity(target, 1);
            }
            RgnSteeringAlgorithmResult.passiveTranslation(target,
                                                          result.passiveTranslation() ? 1 : 0);
            return NativeStatus.encode(result.status());
        } catch (SteeringWire.Failure refusal) {
            return NativeStatus.encode(refusal.status);
        } catch (RegistryException refusal) {
            return NativeStatus.encode(refusal.status());
        } catch (Throwable error) {
            failure.accept(error);
            return RgnNative.rgnCallbackFailure();
        }
    }

    private void charge(long bytes) {
        if (bytes > maximumBytes - used)
            throw new SteeringWire.Failure(Status.MEMORY_LIMIT, Steering.Issue.NONE);
        used += bytes;
    }
    private MemorySegment view(MemorySegment pointer, long bytes) {
        charge(bytes);
        return pointer.reinterpret(bytes, arena, null);
    }
    private void requireActive() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Steering callback belongs to another thread");
        if (!arena.scope().isAlive())
            throw new IllegalStateException("Steering callback has ended");
    }
    @Override
    public long remainingWork() {
        requireActive();
        var status = NativeStatus.decode(RgnNative.rgnSteeringAlgorithmRemaining(token, remaining));
        if (status != Status.READY)
            throw new RegistryException(status);
        return remaining.get(ValueLayout.JAVA_LONG, 0);
    }
    @Override
    public boolean consume(long credits) {
        requireActive();
        if (credits < 0)
            throw new IllegalArgumentException("Credits must be nonnegative");
        var status = NativeStatus.decode(RgnNative.rgnSteeringAlgorithmConsume(token, credits));
        if (status != Status.READY && status != Status.WORK_LIMIT)
            throw new RegistryException(status);
        return status == Status.READY;
    }
    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        requireActive();
        var status = NativeStatus.decode(
            RgnNative.rgnSteeringAlgorithmAllocate(token, bytes, alignment, allocation));
        if (status != Status.READY)
            throw new RegistryException(status);
        return allocation.get(ValueLayout.ADDRESS, 0).reinterpret(bytes, arena, null);
    }

    private Vec3 vector(MemorySegment pointer) {
        return pointer.address() == 0 ? null : GeometryWire.point(view(pointer, RgnVec3.sizeof()));
    }
    private OptionalDouble scalar(MemorySegment pointer) {
        return pointer.address() == 0
            ? OptionalDouble.empty()
            : OptionalDouble.of(view(pointer, ValueLayout.JAVA_DOUBLE.byteSize())
                                    .get(ValueLayout.JAVA_DOUBLE, 0));
    }
    private Steering.Epoch epoch(MemorySegment pointer) {
        return pointer.address() == 0
            ? null
            : SteeringWire.readEpoch(view(pointer, RgnSteeringEpoch.sizeof()));
    }
    private Steering.FacingObservation facing(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringFacingObservation.sizeof());
        return new Steering.FacingObservation(
            GeometryWire.point(RgnSteeringFacingObservation.forward(value)),
            GeometryWire.point(RgnSteeringFacingObservation.angularVelocity(value)),
            SteeringWire.readEpoch(RgnSteeringFacingObservation.epoch(value)),
            vector(RgnSteeringFacingObservation.upHint(value)));
    }
    private Steering.Target target(MemorySegment value) {
        var pointer = RgnSteeringTarget.motion(value);
        Steering.TargetMotion motion = null;
        if (pointer.address() != 0) {
            var data = view(pointer, RgnSteeringTargetMotion.sizeof());
            int kind = RgnSteeringTargetMotion.timeModel(data);
            var model = kind == RgnNative.rgnSteeringLinearTarget() ? Steering.TimeModel.LINEAR
                        : kind == RgnNative.rgnSteeringInstantaneousTarget()
                            ? Steering.TimeModel.INSTANTANEOUS
                            : null;
            if (model == null)
                throw new LinkageError("Unknown native target time model");
            motion = new Steering.TargetMotion(
                GeometryWire.point(RgnSteeringTargetMotion.velocity(data)),
                GeometryWire.revision(RgnSteeringTargetMotion.frame(data)),
                GeometryWire.revision(RgnSteeringTargetMotion.observation(data)),
                RgnSteeringTargetMotion.sampledAt(data), RgnSteeringTargetMotion.validUntil(data),
                model);
        }
        return new Steering.Target(GeometryWire.point(RgnSteeringTarget.position(value)), motion);
    }
    private Steering.Displacement displacement(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringDisplacement.sizeof());
        return new Steering.Displacement(
            GeometryWire.point(RgnSteeringDisplacement.displacement(value)),
            RgnSteeringDisplacement.horizon(value),
            SteeringWire.readEpoch(RgnSteeringDisplacement.epoch(value)));
    }
    private SteeringAlgorithm.Plane plane(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringAlgorithmPlane.sizeof());
        return new SteeringAlgorithm.Plane(
            GeometryWire.point(RgnSteeringAlgorithmPlane.origin(value)),
            GeometryWire.point(RgnSteeringAlgorithmPlane.normal(value)),
            RgnSteeringAlgorithmPlane.signedDistance(value),
            SteeringWire.readEpoch(RgnSteeringAlgorithmPlane.epoch(value)));
    }
    private Steering.DriveTarget drive(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var input = view(pointer, RgnSteeringAlgorithmDrive.sizeof());
        int kind = RgnSteeringAlgorithmDrive.kind(input);
        var value = RgnSteeringAlgorithmDrive.value(input);
        if (kind == RgnNative.rgnSteeringDriveDirection()) {
            var direction = RgnSteeringDriveValue.direction(value);
            return new Steering.Direction(
                GeometryWire.point(RgnSteeringDirection.direction(direction)),
                RgnSteeringDirection.speed(direction));
        }
        if (kind == RgnNative.rgnSteeringDriveVelocity())
            return new Steering.Velocity(GeometryWire.point(RgnSteeringDriveValue.velocity(value)));
        if (kind == RgnNative.rgnSteeringDriveDirectedAcceleration()) {
            var direction = RgnSteeringDriveValue.directedAcceleration(value);
            return new Steering.DirectedAcceleration(
                GeometryWire.point(RgnSteeringDirectedAcceleration.direction(direction)),
                RgnSteeringDirectedAcceleration.magnitude(direction));
        }
        if (kind == RgnNative.rgnSteeringDriveAcceleration())
            return new Steering.Acceleration(
                GeometryWire.point(RgnSteeringDriveValue.acceleration(value)));
        if (kind == RgnNative.rgnSteeringDriveBrake())
            return new Steering.Brake(RgnSteeringDriveValue.deceleration(value));
        if (kind == RgnNative.rgnSteeringDriveCoast())
            return new Steering.Coast();
        throw new LinkageError("Unknown native steering drive");
    }
    private Steering.AngularVelocityTarget angularVelocity(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringAngularVelocity.sizeof());
        return new Steering.AngularVelocityTarget(
            GeometryWire.point(RgnSteeringAngularVelocity.velocity(value)),
            SteeringWire.readEpoch(RgnSteeringAngularVelocity.epoch(value)));
    }
    private Steering.RadiusProgram radius(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringRadiusProgram.sizeof());
        return new Steering.RadiusProgram(
            SteeringWire.readEpoch(RgnSteeringRadiusProgram.begin(value)),
            RgnSteeringRadiusProgram.endTime(value), RgnSteeringRadiusProgram.initialRadius(value),
            RgnSteeringRadiusProgram.finalRadius(value));
    }
    private Steering.Ellipse ellipse(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringEllipse.sizeof());
        return new Steering.Ellipse(GeometryWire.point(RgnSteeringEllipse.firstAxis(value)),
                                    RgnSteeringEllipse.firstRadius(value),
                                    RgnSteeringEllipse.secondRadius(value));
    }
    private Steering.Frame frame(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringFrame.sizeof());
        return new Steering.Frame(GeometryWire.point(RgnSteeringFrame.origin(value)),
                                  GeometryWire.point(RgnSteeringFrame.forward(value)),
                                  GeometryWire.point(RgnSteeringFrame.upHint(value)),
                                  GeometryWire.point(RgnSteeringFrame.linearVelocity(value)),
                                  GeometryWire.point(RgnSteeringFrame.angularVelocity(value)),
                                  SteeringWire.readEpoch(RgnSteeringFrame.epoch(value)),
                                  GeometryWire.revision(RgnSteeringFrame.observation(value)));
    }
    private Steering.Lead lead(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringLead.sizeof());
        return new Steering.Lead(GeometryWire.point(RgnSteeringLead.acceleration(value)),
                                 RgnSteeringLead.anticipation(value),
                                 RgnSteeringLead.modelUntil(value));
    }
    private SteeringAlgorithm.Input input(MemorySegment value) {
        return new SteeringAlgorithm.Input(
            GeometryWire.state(RgnSteeringAlgorithmInput.observed(value)),
            target(RgnSteeringAlgorithmInput.target(value)),
            epoch(RgnSteeringAlgorithmInput.epoch(value)),
            RgnSteeringAlgorithmInput.interval(value),
            vector(RgnSteeringAlgorithmInput.planeNormal(value)),
            vector(RgnSteeringAlgorithmInput.reversalAxis(value)),
            facing(RgnSteeringAlgorithmInput.facing(value)),
            displacement(RgnSteeringAlgorithmInput.displacementPrediction(value)),
            facing(RgnSteeringAlgorithmInput.attitudeTarget(value)),
            plane(RgnSteeringAlgorithmInput.plane(value)),
            drive(RgnSteeringAlgorithmInput.drive(value)),
            angularVelocity(RgnSteeringAlgorithmInput.angularVelocityTarget(value)),
            vector(RgnSteeringAlgorithmInput.linearPlaneNormal(value)),
            radius(RgnSteeringAlgorithmInput.radiusProgram(value)),
            ellipse(RgnSteeringAlgorithmInput.ellipse(value)),
            frame(RgnSteeringAlgorithmInput.orbitFrame(value)),
            lead(RgnSteeringAlgorithmInput.lead(value)));
    }
    private Steering.PredictionSettings prediction(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringPredictionSettings.sizeof());
        return new Steering.PredictionSettings(
            RgnSteeringPredictionSettings.maximumTime(value),
            scalar(RgnSteeringPredictionSettings.maximumAcceleration(value)));
    }
    private Steering.RangeSettings range(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringRangeSettings.sizeof());
        return new Steering.RangeSettings(RgnSteeringRangeSettings.minimumDistance(value),
                                          RgnSteeringRangeSettings.preferredDistance(value),
                                          RgnSteeringRangeSettings.maximumDistance(value),
                                          RgnSteeringRangeSettings.responseTime(value));
    }
    private Steering.FacingSettings facingSettings(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringFacingSettings.sizeof());
        return new Steering.FacingSettings(RgnSteeringFacingSettings.responseTime(value),
                                           RgnSteeringFacingSettings.maximumSpeed(value),
                                           RgnSteeringFacingSettings.maximumAcceleration(value));
    }
    private Steering.SpringSettings spring(MemorySegment pointer) {
        if (pointer.address() == 0)
            return null;
        var value = view(pointer, RgnSteeringSpringSettings.sizeof());
        return new Steering.SpringSettings(
            RgnSteeringSpringSettings.stiffness(value), RgnSteeringSpringSettings.damping(value),
            RgnSteeringSpringSettings.maximumInterval(value),
            scalar(RgnSteeringSpringSettings.preferredDistance(value)));
    }
    private SteeringAlgorithm.Settings settings(MemorySegment value) {
        return new SteeringAlgorithm.Settings(
            RgnSteeringAlgorithmSettings.maximumSpeed(value),
            RgnSteeringAlgorithmSettings.maximumAcceleration(value),
            RgnSteeringAlgorithmSettings.arrivalRadius(value),
            RgnSteeringAlgorithmSettings.slowingRadius(value),
            RgnSteeringAlgorithmSettings.maximumTerms(value),
            RgnSteeringAlgorithmSettings.maximumScratchBytes(value),
            scalar(RgnSteeringAlgorithmSettings.fleeDistance(value)),
            prediction(RgnSteeringAlgorithmSettings.prediction(value)),
            range(RgnSteeringAlgorithmSettings.range(value)),
            scalar(RgnSteeringAlgorithmSettings.tangentialSpeed(value)),
            facingSettings(RgnSteeringAlgorithmSettings.facing(value)),
            scalar(RgnSteeringAlgorithmSettings.planeResponseTime(value)),
            scalar(RgnSteeringAlgorithmSettings.rendezvousResponseTime(value)),
            spring(RgnSteeringAlgorithmSettings.spring(value)));
    }
}
