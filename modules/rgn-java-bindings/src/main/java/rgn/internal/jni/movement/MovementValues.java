// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.movement.CubicMovement;
import rgn.movement.MovementDescription;
import rgn.movement.GravityTransfer;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.support.Status;

/** Closed diagnostic conversion at the public binding boundary, without native ordinal codes. */
public final class MovementValues {
    private MovementValues() {}
    /** Compatibility declaration only; prediction/validation remain in MovementBuilder C++. */
    public static MovementDescription description(CubicMovement value,
                                                  OptionalDouble controlAcceleration,
                                                  boolean poseFromWorld,
                                                  Optional<GravityTransfer> transfer) {
        Objects.requireNonNull(value);
        return new MovementDescription(
            value.speed(), value.acceleration(), value.range(), value.maximumDuration(),
            value.costPerSecond(), value.fixedCost(), value.priority(), value.metric(),
            value.contact(), value.endpoints(), controlAcceleration, poseFromWorld, transfer);
    }
    public static Status status(MovementStatus detail) {
        return switch (Objects.requireNonNull(detail)) {
            case READY -> Status.READY;
            case REFUSED -> Status.REFUSED;
            case UNSUPPORTED -> Status.UNSUPPORTED;
            case INVALID_INPUT, INVALID_SETTINGS -> Status.INVALID;
            case STALE -> Status.STALE;
            case WORK_LIMIT -> Status.WORK_LIMIT;
            case MEMORY_LIMIT, PHASE_LIMIT -> Status.MEMORY_LIMIT;
            case ALLOCATION_FAILURE -> Status.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> Status.CALLBACK_FAILURE;
            case NUMERIC_RANGE -> Status.NUMERIC_RANGE;
            case MISSING_DATA -> Status.MISSING_DATA;
            case UNAVAILABLE -> Status.NATIVE_FAILURE;
        };
    }
    /** The public host callback accepts aggregate statuses, including COLLISION.
     * Other aggregate statuses are not a movement outcome and remain callback failures. */
    public static MovementStatus callback(Status status) {
        return switch (Objects.requireNonNull(status)) {
            case READY -> MovementStatus.READY;
            case REFUSED, COLLISION -> MovementStatus.REFUSED;
            case UNSUPPORTED -> MovementStatus.UNSUPPORTED;
            case INVALID -> MovementStatus.INVALID_INPUT;
            case STALE -> MovementStatus.STALE;
            case WORK_LIMIT -> MovementStatus.WORK_LIMIT;
            case MEMORY_LIMIT -> MovementStatus.MEMORY_LIMIT;
            case ALLOCATION_FAILURE -> MovementStatus.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> MovementStatus.CALLBACK_FAILURE;
            case NUMERIC_RANGE -> MovementStatus.NUMERIC_RANGE;
            case MISSING_DATA -> MovementStatus.MISSING_DATA;
            default -> MovementStatus.CALLBACK_FAILURE;
        };
    }
    public static MovementRefusal refusal(Status status) {
        return Objects.requireNonNull(status) == Status.COLLISION ? MovementRefusal.COLLISION
                                                                  : MovementRefusal.NONE;
    }
}
