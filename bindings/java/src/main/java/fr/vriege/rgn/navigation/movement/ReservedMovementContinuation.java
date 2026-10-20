package fr.vriege.rgn.navigation.movement;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.motion.schedule.NativeMovementContinuation;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Owned native execution of already published independent schedules. Serialize calls,
 * advance the reservation clock first, then apply every controlled result together.
 * Observations must equal the previous full native next states bit for bit. This
 * supports an exact kinematic host, without a new tracking tolerance or retiming.
 * A refusal never brakes, teleports or releases physical occupation; recover safely
 * before moving again. Capture performs no search, scheduling or table publication.
 * Source controller handles may close after capture. Keep the reservation table's
 * clock owner live so the host can advance it before each step.
 */
@SuppressWarnings("exports")
public final class ReservedMovementContinuation extends NativeResource {
    /** Adopts an owned native continuation.
     * @param runtime loaded library
     * @param handle owned native continuation
     * @hidden */
    public ReservedMovementContinuation(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Reads the current group status.
     * @return native group status */
    public MovementContinuationInfo info() {
        return withBorrowedHandle(owner -> NativeMovementContinuation.info(nativeFunctions(), owner));
    }
    /** Proposes one complete native frame.
     * @param observations complete fresh cohort
     * @return all outputs or a typed refusal */
    public MovementContinuationResult step(List<MovementContinuationObservation> observations) {
        return withBorrowedHandle(owner -> {
            try {
                return NativeMovementContinuation.step(nativeFunctions(), owner, observations);
            } catch (RuntimeException | Error failure) {
                // No complete Java result was delivered. Revoke even if native
                // execution committed before a Java allocation/decoding failure.
                // The cursor counts native frames, never physical host application.
                try {
                    nativeFunctions().movement().movementContinuationRevoke(owner);
                } catch (RuntimeException | Error cleanup) {
                    failure.addSuppressed(cleanup);
                }
                throw failure;
            }
        });
    }
    /** Revokes all future movement while retaining the published occupations. */
    public void revoke() {
        withBorrowedHandle(owner -> {
            nativeFunctions().movement().movementContinuationRevoke(owner);
            return null;
        });
    }

    @Override
    protected void destroy(MemorySegment owner) {
        nativeFunctions().movement().movementContinuationDestroy(owner);
    }
}
