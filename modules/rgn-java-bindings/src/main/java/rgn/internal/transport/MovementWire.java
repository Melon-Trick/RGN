// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;
import rgn.internal.ffm.RgnMove;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnObservation;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnSampledMove;
import rgn.internal.ffm.RgnSampledStep;
import rgn.movement.Contact;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.support.Revision;

/** Internal conversion of common physical metadata; retains no input memory. */
public final class MovementWire {
    private MovementWire() {}

    public static MovementStatus movementStatus(int code) {
        if (code == RgnNative.rgnTrajectoryUnavailable())
            return MovementStatus.UNAVAILABLE;
        if (code == RgnNative.rgnTrajectoryReady())
            return MovementStatus.READY;
        if (code == RgnNative.rgnTrajectoryRefused())
            return MovementStatus.REFUSED;
        if (code == RgnNative.rgnTrajectoryUnsupported())
            return MovementStatus.UNSUPPORTED;
        if (code == RgnNative.rgnTrajectoryInvalidInput())
            return MovementStatus.INVALID_INPUT;
        if (code == RgnNative.rgnTrajectoryInvalidSettings())
            return MovementStatus.INVALID_SETTINGS;
        if (code == RgnNative.rgnTrajectoryStale())
            return MovementStatus.STALE;
        if (code == RgnNative.rgnTrajectoryWorkLimit())
            return MovementStatus.WORK_LIMIT;
        if (code == RgnNative.rgnTrajectoryMemoryLimit())
            return MovementStatus.MEMORY_LIMIT;
        if (code == RgnNative.rgnTrajectoryAllocationFailure())
            return MovementStatus.ALLOCATION_FAILURE;
        if (code == RgnNative.rgnTrajectoryCallbackFailure())
            return MovementStatus.CALLBACK_FAILURE;
        if (code == RgnNative.rgnTrajectoryNumericRange())
            return MovementStatus.NUMERIC_RANGE;
        if (code == RgnNative.rgnTrajectoryMissingData())
            return MovementStatus.MISSING_DATA;
        if (code == RgnNative.rgnTrajectoryPhaseLimit())
            return MovementStatus.PHASE_LIMIT;
        throw new LinkageError("Unknown native movement detail: " + code);
    }
    public static MovementRefusal movementRefusal(int code) {
        if (code == RgnNative.rgnMovementRefusalNone())
            return MovementRefusal.NONE;
        if (code == RgnNative.rgnMovementRefusalDuration())
            return MovementRefusal.DURATION;
        if (code == RgnNative.rgnMovementRefusalRange())
            return MovementRefusal.RANGE;
        if (code == RgnNative.rgnMovementRefusalVelocity())
            return MovementRefusal.VELOCITY;
        if (code == RgnNative.rgnMovementRefusalAcceleration())
            return MovementRefusal.ACCELERATION;
        if (code == RgnNative.rgnMovementRefusalLaunch())
            return MovementRefusal.LAUNCH;
        if (code == RgnNative.rgnMovementRefusalLanding())
            return MovementRefusal.LANDING;
        if (code == RgnNative.rgnMovementRefusalSupport())
            return MovementRefusal.SUPPORT;
        if (code == RgnNative.rgnMovementRefusalCollision())
            return MovementRefusal.COLLISION;
        if (code == RgnNative.rgnMovementRefusalCapability())
            return MovementRefusal.CAPABILITY;
        if (code == RgnNative.rgnMovementRefusalCoverage())
            return MovementRefusal.COVERAGE;
        if (code == RgnNative.rgnMovementRefusalEndpoint())
            return MovementRefusal.ENDPOINT;
        throw new LinkageError("Unknown native movement refusal: " + code);
    }
    public static int movementStatus(MovementStatus value) {
        return switch (value) {
            case UNAVAILABLE -> RgnNative.rgnTrajectoryUnavailable();
            case READY -> RgnNative.rgnTrajectoryReady();
            case REFUSED -> RgnNative.rgnTrajectoryRefused();
            case UNSUPPORTED -> RgnNative.rgnTrajectoryUnsupported();
            case INVALID_INPUT -> RgnNative.rgnTrajectoryInvalidInput();
            case INVALID_SETTINGS -> RgnNative.rgnTrajectoryInvalidSettings();
            case STALE -> RgnNative.rgnTrajectoryStale();
            case WORK_LIMIT -> RgnNative.rgnTrajectoryWorkLimit();
            case MEMORY_LIMIT -> RgnNative.rgnTrajectoryMemoryLimit();
            case ALLOCATION_FAILURE -> RgnNative.rgnTrajectoryAllocationFailure();
            case CALLBACK_FAILURE -> RgnNative.rgnTrajectoryCallbackFailure();
            case NUMERIC_RANGE -> RgnNative.rgnTrajectoryNumericRange();
            case MISSING_DATA -> RgnNative.rgnTrajectoryMissingData();
            case PHASE_LIMIT -> RgnNative.rgnTrajectoryPhaseLimit();
        };
    }
    public static int movementRefusal(MovementRefusal value) {
        return switch (value) {
            case NONE -> RgnNative.rgnMovementRefusalNone();
            case DURATION -> RgnNative.rgnMovementRefusalDuration();
            case RANGE -> RgnNative.rgnMovementRefusalRange();
            case VELOCITY -> RgnNative.rgnMovementRefusalVelocity();
            case ACCELERATION -> RgnNative.rgnMovementRefusalAcceleration();
            case LAUNCH -> RgnNative.rgnMovementRefusalLaunch();
            case LANDING -> RgnNative.rgnMovementRefusalLanding();
            case SUPPORT -> RgnNative.rgnMovementRefusalSupport();
            case COLLISION -> RgnNative.rgnMovementRefusalCollision();
            case CAPABILITY -> RgnNative.rgnMovementRefusalCapability();
            case COVERAGE -> RgnNative.rgnMovementRefusalCoverage();
            case ENDPOINT -> RgnNative.rgnMovementRefusalEndpoint();
        };
    }
    public static int contact(Contact value) {
        return switch (value) {
            case CONTINUOUS_SUPPORT -> RgnNative.rgnContinuousSupport();
            case ENDPOINT_SUPPORT -> RgnNative.rgnEndpointSupport();
            case TAKEOFF_AND_LANDING -> RgnNative.rgnTakeoffAndLanding();
        };
    }

    // Three closed ABI values: O(1) time and no per-call allocation. Do not
    // interpret enum ordinals as protocol codes; reject an unknown native value.
    public static Contact contact(int code) {
        if (code == RgnNative.rgnContinuousSupport())
            return Contact.CONTINUOUS_SUPPORT;
        if (code == RgnNative.rgnEndpointSupport())
            return Contact.ENDPOINT_SUPPORT;
        if (code == RgnNative.rgnTakeoffAndLanding())
            return Contact.TAKEOFF_AND_LANDING;
        throw new LinkageError("Unknown RGN contact " + code);
    }

    public static MovementPhase phase(MemorySegment value) {
        return new MovementPhase(
            GeometryWire.state(RgnPhase.initial(value)),
            GeometryWire.state(RgnPhase.terminal(value)),
            GeometryWire.revision(RgnPhase.model(value)), RgnPhase.duration(value),
            RgnPhase.cost(value), contact(RgnPhase.contact(value)),
            GeometryWire.point(RgnPhase.initialVelocityChange(value)),
            GeometryWire.point(RgnPhase.terminalVelocityChange(value)), RgnPhase.extension(value));
    }
    public static void write(MemorySegment output, Observation value) {
        GeometryWire.write(RgnObservation.source(output), value.source());
        GeometryWire.write(RgnObservation.state(output), value.state());
        RgnObservation.body(output, value.body());
        RgnObservation.version(output, value.version());
        RgnObservation.time(output, value.time());
        RgnObservation.hasOwner(output, value.owner().isPresent() ? 1 : 0);
        if (value.owner().isPresent()) {
            GeometryWire.write(RgnObservation.owner(output), value.owner().get());
        }
    }

    public static Observation observation(MemorySegment value) {
        var owner = RgnObservation.hasOwner(value) == 0
                        ? Optional.<Revision>empty()
                        : Optional.of(GeometryWire.revision(RgnObservation.owner(value)));
        return new Observation(RgnObservation.body(value),
                               GeometryWire.revision(RgnObservation.source(value)),
                               RgnObservation.version(value), RgnObservation.time(value),
                               GeometryWire.state(RgnObservation.state(value)), owner);
    }
    public static void write(MemorySegment output, CubicMovement value) {
        GeometryWire.write(RgnMove.model(output), value.model());
        RgnMove.speed(output, value.speed());
        RgnMove.acceleration(output, value.acceleration());
        RgnMove.range(output, value.range());
        RgnMove.maximumDuration(output, value.maximumDuration());
        RgnMove.generationDistance(output, value.generationDistance());
        RgnMove.duration(output, value.duration());
        RgnMove.costPerSecond(output, value.costPerSecond());
        RgnMove.fixedCost(output, value.fixedCost());
        RgnMove.priority(output, value.priority());
        RgnMove.metric(output, metric(value.metric()));
        RgnMove.contact(output, MovementWire.contact(value.contact()));
        RgnMove.endpoints(output, endpoints(value.endpoints()));
    }
    public static void write(MemorySegment output, SampledMovement value, long firstStep,
                             long stepCount) {
        GeometryWire.write(RgnSampledMove.model(output), value.model());
        GeometryWire.write(RgnSampledMove.initial(output), value.initial());
        RgnSampledMove.firstStep(output, firstStep);
        RgnSampledMove.stepCount(output, stepCount);
        RgnSampledMove.maximumBytes(output, value.maximumBytes());
        RgnSampledMove.cost(output, value.cost());
        RgnSampledMove.priority(output, value.priority());
        RgnSampledMove.contact(output, MovementWire.contact(value.contact()));
    }
    public static void write(MemorySegment output, SampledMovementStep value) {
        GeometryWire.write(RgnSampledStep.terminal(output), value.terminal());
        GeometryWire.write(RgnSampledStep.sweep(output), value.sweep());
    }
    public static int metric(MovementMetric value) {
        return switch (value) {
            case SPATIAL -> RgnNative.rgnSpatial();
            case GRAVITY_PLANE -> RgnNative.rgnGravityPlane();
        };
    }

    public static int endpoints(EndpointSupport value) {
        return switch (value) {
            case ANY -> RgnNative.rgnSupportAny();
            case REQUIRED -> RgnNative.rgnSupportRequired();
            case FORBIDDEN -> RgnNative.rgnSupportForbidden();
        };
    }
    public static MovementMetric metric(int code) {
        if (code == RgnNative.rgnSpatial())
            return MovementMetric.SPATIAL;
        if (code == RgnNative.rgnGravityPlane())
            return MovementMetric.GRAVITY_PLANE;
        throw new LinkageError("Unknown RGN movement metric " + code);
    }
    public static EndpointSupport endpoints(int code) {
        if (code == RgnNative.rgnSupportAny())
            return EndpointSupport.ANY;
        if (code == RgnNative.rgnSupportRequired())
            return EndpointSupport.REQUIRED;
        if (code == RgnNative.rgnSupportForbidden())
            return EndpointSupport.FORBIDDEN;
        throw new LinkageError("Unknown RGN endpoint support " + code);
    }

    // M immutable declarations take O(M) writes and O(1) local state, excluding
    // the arena-owned wire buffer and the separately bounded native copies.
    public static MemorySegment moves(Arena call, List<CubicMovement> moves, int count) {
        var output = RgnMove.allocateArray(count, call);
        int index = 0;
        for (var move : moves) {
            write(RgnMove.asSlice(output, index++), move);
        }
        requireSize(index, count);
        return output;
    }

    public static void requireSize(long actual, long expected) {
        if (actual != expected) {
            throw new IllegalArgumentException("Ground input lists changed during open");
        }
    }
}
