// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.coordination;

import java.util.List;
import java.util.Optional;
import rgn.internal.jni.coordination.NativeCoordinationSchedule;
import rgn.movement.State;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchStrategy;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Owner-thread selection of tentative time slots over host-declared physical routes. */
public interface CoordinationSchedule extends AutoCloseable {
    record
        Route(long body, List<State> states, List<Revision> legModels, List<Revision> holdModels) {}

    record
        Settings(double startTime, double slotDuration, double clockTolerance, int maximumMembers,
                 long maximumSlots, boolean simultaneous, boolean progressingPrefix,
                 long[] subgroupMasks, long maximumAutomaticSubgroups) {
        public Settings {
            if (maximumMembers < 0 || maximumSlots < 0 || maximumAutomaticSubgroups < 0)
                throw new IllegalArgumentException("Negative calendar limit");
        }
    }

    /** Work is cumulative for capture, proof, search, path selection and decoding.
     * Storage bounds retained native input/path and fixed decode scratch. Callback bytes bound
     * the callback payload and scoped scratch. Search has its own caps. JVM/host allocations,
     * allocator metadata and built-in strategy entries are outside these byte counts. */
    record Limits(long work, long maximumStorageBytes, long maximumCallbackBytes,
                  long maximumControlBytes, int maximumPathSteps, SearchQuery.Limits search) {
        public Limits {
            if (work < 0 || maximumStorageBytes < 0 || maximumCallbackBytes < 0 ||
                maximumControlBytes < 0 || maximumPathSteps < 0)
                throw new IllegalArgumentException("Negative calendar grant");
        }
    }

    /** Detached values in route order. The arrays belong to this value, with no backing native view. */
    record Slot(long index, double begin, double end, long[] progress, boolean[] moving) {}
    record Check(Availability status, boolean admissible) {}

    /** Immutable planning view. The revision covers the inputs and model semantics checked by the
     * provider. READY/admissible certifies the full tentative slot, including holds, phases,
     * commitments, applicable contingencies and external actors. Gaps return MISSING_DATA.
     * All callbacks are synchronous, with no effects or reentry. The context expires on return. */
    interface World {
        Revision revision();
        Check check(Slot slot, QueryContext context);
        Availability exhaustion();
    }

    record Resources(long work, long storageBytes, long peakStorageBytes, long controlBytes) {}
    record
        Build(Availability status, Resources resources, Optional<CoordinationSchedule> schedule) {}
    record Search(Revision revision, SearchQuery.Phase phase, long pathSize, double cost,
                  SearchQuery.Statistics statistics, Resources resources) {}
    record SlotRead(Availability status, Optional<Slot> slot, Resources resources) {}

    /** Inputs stay unchanged during capture. The world checks these same routes and clock.
     * Each route has one more state than legs and one hold model per state. A selected slot
     * requires separate physical admission and observed receipts before publication can advance. */
    static Build open(World world, Revision revision, List<Route> routes, Settings settings,
                      SearchStrategy strategy, Limits limits) {
        return NativeCoordinationSchedule.open(world, revision, routes, settings, strategy, limits);
    }

    /** Opens this calendar with an already registered strategy.
     * Key conversion consumes the calendar's work and temporary storage.
     * The selected query keeps its own factory state until selection or close.
     * Slots are tentative and still require physical admission and receipts. */
    static Build open(World world, Revision revision, List<Route> routes, Settings settings,
                      String strategyKey, SearchRegistry registry, Limits limits) {
        return NativeCoordinationSchedule.open(world, revision, routes, settings, strategyKey,
                                               registry, limits);
    }

    Search read();
    Search advance(long maximumExpansions);
    /** Freeze the native result once. Later reads do not copy the full path again. */
    Availability select();
    /** An unsuccessful read returns no slot. Index zero is the first edge, if present. */
    SlotRead slot(long index);
    /** The single borrowed replay cursor. Select a path before opening its first slot. */
    CoordinationReplay replay();
    @Override void close();
}
