// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.support;

/** Closed status set of the shared binding protocol. Specific issues remain with their family. */
public enum Status {
    READY,
    PLANNING,
    NO_PATH,
    INVALID,
    UNSUPPORTED,
    WORK_LIMIT,
    MEMORY_LIMIT,
    STALE,
    CALLBACK_FAILURE,
    ALLOCATION_FAILURE,
    NATIVE_FAILURE,
    WRONG_THREAD,
    REENTRANT,
    REFUSED,
    ABSENT,
    COLLISION,
    MISSING_DATA,
    NUMERIC_RANGE,
    AUTHORITY_UNRESOLVED,
    CANCELLED
}
