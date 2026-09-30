package fr.vriege.beyondthestar.internal.coordination.reservation;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.coordination.ReservationConflict;
import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import java.lang.foreign.MemorySegment;

/** Shared reservation result codec. */
public final class NativeReservation {
    private NativeReservation() {}

    public static ReservationConflict readConflict(MemorySegment output) {
        return new ReservationConflict(
                ReservationStatus.fromNative(output.get(JAVA_INT, NativeAbi.ReservationConflict.STATUS)),
                output.get(JAVA_LONG, NativeAbi.ReservationConflict.OTHER_AGENT),
                output.get(JAVA_DOUBLE, NativeAbi.ReservationConflict.SECONDS));
    }

    public static void writeBody(MemorySegment out, ReservationExecution binding) {
        out.set(JAVA_LONG, NativeAbi.DrivenReservationBody.REVISION, binding.revision());
        out.set(JAVA_LONG, NativeAbi.DrivenReservationBody.IDENTITY, binding.identity());
        out.set(JAVA_FLOAT, NativeAbi.DrivenReservationBody.RADIUS, binding.radius());
        NativeGeometry.writeVec3(out, NativeAbi.DrivenReservationBody.CENTER_OFFSET, binding.centerOffset());
    }
}
