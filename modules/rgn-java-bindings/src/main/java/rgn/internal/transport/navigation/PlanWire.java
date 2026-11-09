// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.navigation;

import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.NavigationPlan.Report;
import rgn.support.Status;

/** Common plan diagnostics, independent of a provider or execution owner. */
public final class PlanWire {
    private PlanWire() {}

    public static Report report(MemorySegment value) {
        return new Report(NativeStatus.decode(RgnPlanReport.status(value)),
            RgnPlanReport.work(value), RgnPlanReport.phases(value), RgnPlanReport.cost(value),
            RgnPlanReport.duration(value));
    }
    public static Report readReport(Status code, MemorySegment buffer) {
        if (RgnPlanReport.status(buffer) != NativeStatus.encode(code)) {
            return new Report(code, 0, 0, 0, 0);
        }
        return report(buffer);
    }
}
