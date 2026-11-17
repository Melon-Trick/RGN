// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.coordination;

import java.util.List;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution;

/** Borrowed cursor on a selected calendar. All operations use its original grant and owner thread. */
public interface CoordinationReplay {
    enum Status {
        READY,
        AWAITING_BOUNDARY,
        AWAITING_RECEIPT,
        COMPLETED,
        STALE,
        INVALID,
        STATE_LIMIT,
        NUMERIC_RANGE,
        WORK_LIMIT,
        REFUSED,
        MEMORY_LIMIT,
        ALLOCATION_FAILURE
    }

    record Member(MovementExecution execution, Observation observation) {}
    record Report(Status status, long nextSlot, long work) {}
    /** Index of the next slot to settle, available without work credit or host callbacks. */
    long nextSlot();

    /** Open the next slot with one ready single-phase authority and observation per declared route.
     * For a calendar without edges, use an empty list. */
    Report open(List<Member> members);

    /** Opens a slot and copies its starting progress in route order into the supplied array.
     * The array must have room for every route when opening a slot. READY writes that prefix.
     * The suffix and all outputs on other statuses remain intact. Copy work uses the same grant. */
    Report open(List<Member> members, long[] progress);

    /** Check the actual pending begin just before the host's atomic publication.
     * Group verification, permits and command submission remain with their existing owners. */
    Report approve(int member, MovementExecution execution, Observation fresh);

    /** Read genuine final arrivals in route order. Revisions may prevent future publication
     * while permitting settlement of an effect already applied. Closing the calendar discards
     * the cursor only. Any unresolved command still belongs to its physical authority. */
    Report settle(List<MovementExecution> executions);
}
