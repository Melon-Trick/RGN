// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

/** Native outcomes of the mission interpreter and its builders. */
public enum MissionStatus {
    READY,
    WAITING_FOR_OBSERVATION,
    INVALID_INPUT,
    REFUSED,
    NODE_LIMIT,
    DEPTH_LIMIT,
    BRANCH_LIMIT,
    WORK_LIMIT,
    MEMORY_LIMIT,
    ALLOCATION_FAILURE,
    CALLBACK_FAILURE
}
