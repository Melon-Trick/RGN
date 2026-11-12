// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

/** Exact native movement outcome; UNAVAILABLE means no native result was obtained. */
public enum MovementStatus {
    UNAVAILABLE,
    READY,
    REFUSED,
    UNSUPPORTED,
    INVALID_INPUT,
    INVALID_SETTINGS,
    STALE,
    WORK_LIMIT,
    MEMORY_LIMIT,
    ALLOCATION_FAILURE,
    CALLBACK_FAILURE,
    NUMERIC_RANGE,
    MISSING_DATA,
    PHASE_LIMIT
}
