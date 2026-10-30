package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.coordination.guidance.NativeStationaryCohort;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import fr.vriege.rgn.navigation.movement.MovementPreparationStatus;
import fr.vriege.rgn.navigation.movement.PreparedMovement;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Owned native cohort. No reservation publication or movement is implied.
 * Close independently of extracted candidates; serialize world/source changes and operations.
 * Before an atomic publication, revalidate host intentions, physical observations, permissions
 * and {@link #sourceStatus()}; execution must preserve the complete certified waits and holds.
 */
@SuppressWarnings("exports")
public final class PreparedStationaryCohort extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle owned native preparation
     * @hidden */
    public PreparedStationaryCohort(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Reads diagnostics, including refusals.
     * @return immutable native outcome */
    public StationaryCohortInfo info() {
        return withBorrowedHandle(owner -> NativeStationaryCohort.info(nativeFunctions(), owner));
    }
    /** Reads a frozen member receipt.
     * @param index input member index
     * @return native receipt */
    public StationaryCohortReceipt member(long index) {
        return withBorrowedHandle(owner -> NativeStationaryCohort.member(nativeFunctions(), owner, index));
    }
    /** Copies the selected input-index permutation; empty on refusal.
     * @return immutable selected order */
    public List<Long> order() {
        return withBorrowedHandle(owner -> NativeStationaryCohort.order(nativeFunctions(), owner));
    }
    /** Copies the full occupied trace, including initial waits and common terminal holds.
     * @param index input member index
     * @return immutable native occupied points */
    public List<TimedPoint> points(long index) {
        return withBorrowedHandle(owner -> NativeStationaryCohort.points(nativeFunctions(), owner, index));
    }
    /** Retains an independent raw prepared movement, with its matching native forecast.
     * @param index input member index
     * @return independently closeable candidate */
    public PreparedMovement candidate(long index) {
        return withBorrowedHandle(owner -> NativeStationaryCohort.candidate(nativeFunctions(), owner, index));
    }
    /** Rechecks captured world generations and controls, not unknown host physical/intention state.
     * @return exact native validity/refusal */
    public MovementPreparationStatus sourceStatus() {
        return withBorrowedHandle(owner -> NativeStationaryCohort.sourceStatus(nativeFunctions(), owner));
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().stationaryGround().cohortDestroy(handle);
    }
}
