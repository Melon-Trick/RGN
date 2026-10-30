package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.internal.configuration.NavigationDefaults;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import java.util.Objects;

/** Explicit collective permission; it never follows individual route permission.
 * Zero ceilings are ungranted and yield a native invalid-request diagnostic.
 * @param maximumBodies members plus all fixed observations
 * @param maximumOrders cumulative order attempts
 * @param maximumCertificateChecks cumulative initial and full-cohort checks
 * @param trackingMargin unchanged moving-body tracking allowance
 * @param forecast common clock and cumulative physical forecast quota; braking and a global offset are unsupported
 */
public record StationaryCohortGrant(
        long maximumBodies,
        long maximumOrders,
        long maximumCertificateChecks,
        float trackingMargin,
        MotionScheduleConfig forecast) {
    /** Validates transport extents, without granting or running a search. */
    public StationaryCohortGrant {
        Objects.requireNonNull(forecast);
        if (maximumBodies < 0 || maximumOrders < 0 || maximumCertificateChecks < 0)
            throw new IllegalArgumentException("cohort ceilings must be unsigned");
    }
    /** Uses schema-owned margin and forecast defaults; all collective ceilings remain explicit.
     * @param maximumBodies bodies
     * @param maximumOrders orders
     * @param maximumCertificateChecks certificate checks
     */
    public StationaryCohortGrant(long maximumBodies, long maximumOrders, long maximumCertificateChecks) {
        this(
                maximumBodies,
                maximumOrders,
                maximumCertificateChecks,
                NavigationDefaults.Runtime.ReservationRecovery.TRACKING_MARGIN,
                MotionScheduleConfig.defaults());
    }
}
