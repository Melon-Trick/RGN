package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.coordination.ReservationConflict;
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
}
