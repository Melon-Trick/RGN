// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport;

import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.support.Status;

/** Shared preflight diagnostics; never creates or changes a native grant. */
public final class BindingFailures {
    private BindingFailures() {}

    public static PlanningException inputLimit() {
        return new PlanningException(new Report(Status.MEMORY_LIMIT, 0, 0, 0, 0), null);
    }
}
