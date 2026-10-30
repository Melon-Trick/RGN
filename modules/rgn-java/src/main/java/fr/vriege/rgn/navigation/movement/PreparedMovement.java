package fr.vriege.rgn.navigation.movement;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.motion.schedule.NativeMovementPreparation;
import fr.vriege.rgn.navigation.coordination.MotionSchedule;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Owned initial controller and matching native forecast. A refused preparation still owns
 * a diagnostic handle. No partial controller or forecast is published on refusal.
 * Close this handle after copying/using its result; controller copies close independently.
 */
@SuppressWarnings("exports")
public final class PreparedMovement extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned preparation
     * @hidden */
    public PreparedMovement(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /** Reads cumulative work and the exact result.
     * @return immutable diagnostic */
    public MovementPreparationInfo info() {
        return withBorrowedHandle(owner -> NativeMovementPreparation.info(nativeFunctions(), owner));
    }
    /** Copies the completed forecast into Java-owned points.
     * @return native finite forecast
     * @throws IllegalStateException if preparation did not succeed */
    public MotionSchedule forecast() {
        return withBorrowedHandle(owner -> NativeMovementPreparation.forecast(nativeFunctions(), owner));
    }
    /** Copies the INITIAL controller with the chosen mode; it has not consumed the forecast.
     * The copied identifiers/owner are charged on the original ledger, including coexistence.
     * @return independent controller, to close separately */
    public MovementController controller() {
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var result = new MovementController(
                        nativeFunctions(), nativeFunctions().movement().movementPreparationController(owner, arena));
                try {
                    result.refreshNativeProgress();
                    return result;
                } catch (RuntimeException | Error failure) {
                    result.close();
                    throw failure;
                }
            }
        });
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().movement().movementPreparationDestroy(handle);
    }
}
