package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.formation.NativeMovingFormation;
import fr.vriege.beyondthestar.navigation.coordination.Reservations;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Retained native group geometry and physical forecast. Terrain/profile snapshots survive closure
 * of the original inputs. Pure stepAt calls use an explicit index; Engine-prepared programs instead
 * advance their shared native cursor through NavigationEngine.updateMovingFormation. */
@SuppressWarnings("exports")
public final class MovingFormationProgram extends NativeResource {
    /** Infrastructure owner.
     * @param runtime loaded library
     * @param handle owned native program
     * @hidden */
    public MovingFormationProgram(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Copies an independent immutable diagnostic and timeline snapshot.
     * @return native result */
    public MovingFormationResult snapshot() {
        return withBorrowedHandle(value -> NativeMovingFormation.snapshot(nativeFunctions(), value));
    }
    /** Certifies a whole next group without maintaining a Java cursor.
     * @param point common current timeline point
     * @param observations actual states in the retained member order
     * @param table optional live reservation table
     * @param revision table generation
     * @param control shared execution control
     * @return whole proposal, or empty outputs on failure */
    public MovingFormationStep stepAt(
            long point, List<MovementState> observations, Reservations table, long revision, ExecutionControl control) {
        return NativeMovingFormation.step(nativeFunctions(), this, point, observations, table, revision, control);
    }
    /** Certifies a next group without a reservation table.
     * @param point common current timeline point
     * @param observations actual member states
     * @return whole next group proposal */
    public MovingFormationStep stepAt(long point, List<MovementState> observations) {
        return stepAt(point, observations, null, 0, ExecutionControl.defaults());
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().formation().movingFormationDestroy(value);
    }
}
