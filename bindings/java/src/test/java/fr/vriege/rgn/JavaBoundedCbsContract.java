package fr.vriege.rgn;

import fr.vriege.rgn.navigation.coordination.PreparedReservationCatalog;
import fr.vriege.rgn.navigation.coordination.ReservationCbsConfig;
import fr.vriege.rgn.navigation.coordination.ReservationCbsSearchAlgorithm;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import java.util.List;

final class JavaBoundedCbsContract {
    private JavaBoundedCbsContract() {}

    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static ReservationRecoveryConfig configured(ReservationRecoveryConfig source, double factor) {
        var cbs = source.cbsSettings();
        return new ReservationRecoveryConfig(
                source.timeStep(),
                source.trackingMargin(),
                source.maximumSteps(),
                source.goalHoldSeconds(),
                source.maximumAgents(),
                source.maximumPoints(),
                source.braking(),
                source.delayDeparture(),
                source.maximumPriorityOrders(),
                source.algorithm(),
                new ReservationCbsConfig(
                        cbs.maximumNodes(),
                        cbs.maximumExpansions(),
                        cbs.maximumBytes(),
                        cbs.memoryBudget(),
                        cbs.execution(),
                        ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL,
                        factor));
    }

    static void verify(Reservations table, List<PreparedReservationCatalog> catalogs, ReservationRecoveryConfig exact) {
        var before = table.info();
        var reference = table.previewCatalog(catalogs, exact);
        require(reference.recovery().status() == PathResultStatus.SUCCESS, "bounded CBS requires a feasible oracle");
        double optimum = reference.metrics().totalArrivalSeconds();
        for (double factor : new double[] {1., Math.nextUp(1.), 1.01, 1.25, 2.}) {
            var config = configured(exact, factor);
            var result = table.previewCatalog(catalogs, config);
            require(
                    result.recovery().status() == PathResultStatus.SUCCESS
                            && result.metrics().totalArrivalSeconds() >= optimum
                            && result.metrics().totalArrivalSeconds() <= factor * optimum
                            && before.equals(table.info()),
                    "bounded native catalog guarantee and pure preview");
            if (factor == 1.)
                require(
                        result.selectedRoutes().equals(reference.selectedRoutes())
                                && result.recovery()
                                        .schedules()
                                        .equals(reference.recovery().schedules())
                                && result.metrics().expansions()
                                        == reference.metrics().expansions(),
                        "factor one native exact parity");
        }
        var config = configured(exact, 1.25);
        var preview = table.previewCatalog(catalogs, config);
        var published = table.publishCatalog(catalogs, config);
        require(
                published.recovery().status() == PathResultStatus.SUCCESS
                        && published.selectedRoutes().equals(preview.selectedRoutes())
                        && published
                                .recovery()
                                .schedules()
                                .equals(preview.recovery().schedules()),
                "bounded native atomic publication matches preview");
        var cbs = exact.cbsSettings();
        require(
                new ReservationCbsConfig(cbs.maximumNodes(), cbs.maximumExpansions(), cbs.maximumBytes(), null)
                                        .searchAlgorithm()
                                == ReservationCbsSearchAlgorithm.EXACT
                        && new ReservationCbsConfig(
                                                cbs.maximumNodes(),
                                                cbs.maximumExpansions(),
                                                cbs.maximumBytes(),
                                                null,
                                                cbs.execution())
                                        .maximumObjectiveFactor()
                                == 1.,
                "old constructors preserve exact defaults");
        for (double factor : new double[] {0., Math.nextDown(1.), Double.NaN, Double.POSITIVE_INFINITY}) {
            boolean rejected = false;
            try {
                configured(exact, factor);
            } catch (IllegalArgumentException expected) {
                rejected = true;
            }
            require(rejected, "invalid bounded factor rejected before native transport");
        }
    }
}
