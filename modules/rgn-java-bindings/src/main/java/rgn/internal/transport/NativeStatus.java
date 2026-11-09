// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import rgn.GroundPlanner.Status;
import rgn.internal.ffm.RgnNative;

/** Internal C ABI codec. The public enum has no native fields or initialization. */
public final class NativeStatus {
    // S closed status values: O(S) one-time storage/setup, O(1) conversion
    // and temporary storage per call. No map or scan is created per agent.
    private static final Status[] decoded = new Status[Status.values().length];
    private static final int[] encoded = new int[Status.values().length];

    private NativeStatus() {}
    static {
        register(Status.READY, RgnNative.rgnReady());
        register(Status.PLANNING, RgnNative.rgnPlanning());
        register(Status.NO_PATH, RgnNative.rgnNoPath());
        register(Status.INVALID, RgnNative.rgnInvalid());
        register(Status.UNSUPPORTED, RgnNative.rgnUnsupported());
        register(Status.WORK_LIMIT, RgnNative.rgnWorkLimit());
        register(Status.MEMORY_LIMIT, RgnNative.rgnMemoryLimit());
        register(Status.STALE, RgnNative.rgnStale());
        register(Status.CALLBACK_FAILURE, RgnNative.rgnCallbackFailure());
        register(Status.ALLOCATION_FAILURE, RgnNative.rgnAllocationFailure());
        register(Status.NATIVE_FAILURE, RgnNative.rgnNativeFailure());
        register(Status.WRONG_THREAD, RgnNative.rgnWrongThread());
        register(Status.REENTRANT, RgnNative.rgnReentrant());
        register(Status.REFUSED, RgnNative.rgnRefused());
        register(Status.ABSENT, RgnNative.rgnAbsent());
        register(Status.COLLISION, RgnNative.rgnCollision());
        register(Status.MISSING_DATA, RgnNative.rgnMissingData());
        register(Status.NUMERIC_RANGE, RgnNative.rgnNumericRange());
        register(Status.AUTHORITY_UNRESOLVED, RgnNative.rgnAuthorityUnresolved());
        register(Status.CANCELLED, RgnNative.rgnCancelled());
        for (var status : Status.values()) {
            if (decoded[encoded[status.ordinal()]] != status)
                throw new LinkageError("Incomplete RGN status catalogue");
        }
    }

    private static void register(Status value, int code) {
        // The closed ABI status set has one dense code per public value.
        // Verify that invariant at initialization rather than treating a new
        // native value or an enum ordinal as an implicitly supported code.
        if (code < 0 || code >= decoded.length || decoded[code] != null)
            throw new LinkageError("Invalid RGN status catalogue");
        decoded[code] = value;
        encoded[value.ordinal()] = code;
    }

    public static Status decode(int code) {
        if (code < 0 || code >= decoded.length || decoded[code] == null)
            throw new LinkageError("Unknown RGN native status " + code);
        return decoded[code];
    }

    public static int encode(Status status) {
        return encoded[status.ordinal()];
    }
}
