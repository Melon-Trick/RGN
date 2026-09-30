package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.motion.tracking.NativeTracking;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Native stateful trajectory maintenance over a retained Volume generation.
 * Updates can refit the supplied trajectory. This service does not run a path search or move an actor.
 * Serialize updates, resets and source mutations. Closing the source handles does not close this owner.
 */
@SuppressWarnings("exports")
public final class TrajectoryTracker extends NativeResource {
    /** Infrastructure constructor.
     *
     * @param functions loaded runtime
     *
     * @param handle owned tracker
     * @hidden */
    public TrajectoryTracker(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Projects the agent and maintains the accepted target. Host smoothing exceptions preserve their cause.
     *
     * @param trajectory mutable native trajectory belonging to this runtime
     *
     * @param agent current position
     *
     * @param target desired endpoint
     *
     * @return native decision and latest projection */
    public TrajectoryTrackingInfo update(NavigationTrajectory trajectory, Vec3 agent, Vec3 target) {
        return withBorrowedHandle(tracker -> trajectory.borrow(
                nativeFunctions(), curve -> NativeTracking.update(nativeFunctions(), tracker, curve, agent, target)));
    }
    /** Reads the most recent decision, initially INVALID with zero projection.
     *
     * @return native state */
    public TrajectoryTrackingInfo info() {
        try (var arena = Arena.ofConfined()) {
            var info = NativeStructures.structure(arena, NativeAbi.TrajectoryTrackingInfo.SIZE);
            nativeFunctions().tracking().trackerInfo(handle(), info);
            return NativeTracking.read(info);
        }
    }
    /** Clears the target anchor and projection; does not modify the trajectory. */
    public void reset() {
        nativeFunctions().tracking().trackerReset(handle());
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().tracking().trackerDestroy(current);
    }
}
