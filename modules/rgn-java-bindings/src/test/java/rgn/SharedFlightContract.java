// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.JniDroneContract.Expected;
import rgn.JniDroneContract.Flight;
import rgn.JniDroneContract.Run;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

/** The map and catalogue survive all pairs. Authority, body, profile and trace stay local. */
final class SharedFlightContract {
    private static final long WORK = 1_000_000, BYTES = 1 << 20;
    private static final Revision CATALOGUE = new Revision(72, 1);

    private static MovementCatalogue.Entry entry(String name, long id, double acceleration,
                                                 double seconds) {
        var flight = new MovementDescription(
            100, acceleration, 100, 10, 1, 0, 0, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
            EndpointSupport.FORBIDDEN, OptionalDouble.of(acceleration), false, Optional.empty());
        return new MovementCatalogue.Entry(
            name, new MovementCatalogue.Declared(new Revision(id, 1), flight),
            new MovementCatalogue.Generation(100, List.of(seconds)));
    }

    private static NavigationProfile resolve(MovementCatalogue catalogue, String name,
                                             int revision) {
        var base = NavigationContextContract.chainSettings(WORK, BYTES, 0, BYTES, 3);
        var settings = new ProfileComposition.Settings(
            new ProfileComposition.Revisions(new Revision(60, 1), new Revision(71, revision),
                                             new Revision(61, revision)),
            base.setup(), base.capture(), base.staging(), base.maximumStrategyKeyBytes(),
            base.maximumWireBytes(), base.maximumFollowingCandidates(),
            base.maximumFollowingBytes());
        try (var selection =
                 catalogue.select(new MovementCatalogue.SelectionLimits(4, 128, 16, BYTES), name);
             var builder = NavigationProfile.profile(settings)) {
            return builder.movements(selection)
                .routing(SearchStrategy.A_STAR)
                .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .125))
                .limits(new NavigationProfile.Limits(128, 128, 1 << 23, BYTES, BYTES, 128, BYTES,
                                                     BYTES, 65536))
                .repair(new RepairSettings(new Revision(62, revision), IncrementalStrategy.LPA_STAR,
                                           BYTES, 128))
                .resolve(CATALOGUE);
        }
    }

    static void run(NavigationContext context) {
        var entries =
            List.of(entry("light", 30, 8, 2), entry("cargo", 31, 1, 4), entry("limited", 32, 1, 2));
        try (var catalogue =
                 MovementCatalogue
                     .create(CATALOGUE, entries,
                             new MovementCatalogue.Limits(4, 128, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var light = resolve(catalogue, "light", 2); var cargo = resolve(catalogue, "cargo", 3);
             var limited = resolve(catalogue, "limited", 4)) {
            for (int scenario = 1; scenario <= 4; ++scenario) {
                boolean swap = scenario == 2;
                boolean shortened = scenario == 3;
                var a = new Flight(light, new Revision(61, 2), new Revision(7, 1), 1, .2,
                                   swap ? 7 : 1, 16, 2, Expected.ARRIVAL,
                                   "light 30 1 spatial cost 1 0 0 acceleration 8", true);
                var b = new Flight(shortened ? limited : cargo, new Revision(61, shortened ? 4 : 3),
                                   new Revision(8, 1), 2, .4, swap ? 1 : 7, 2, shortened ? 2 : 4,
                                   swap        ? Expected.COLLISION
                                   : shortened ? Expected.ACCELERATION
                                               : Expected.ARRIVAL,
                                   (shortened ? "limited 32" : "cargo 31") +
                                       " 1 spatial cost 1 0 0 acceleration 1",
                                   true);
                try (var autoA = new Run(context, a, true); var autoB = new Run(context, b, true);
                     var manualA = new Run(context, a, false);
                     var manualB = new Run(context, b, false)) {
                    if (scenario == 4) {
                        JniDroneContract.drive(autoB, autoA);
                        JniDroneContract.drive(manualB, manualA);
                    } else {
                        JniDroneContract.drive(autoA, autoB);
                        JniDroneContract.drive(manualA, manualB);
                    }
                    manualA.compare(context, autoA);
                    manualB.compare(context, autoB);
                    for (var run : List.of(autoA, autoB, manualA, manualB))
                        run.report(scenario);
                    manualA.emit("rgn-shared", 2 * scenario - 1);
                    manualB.emit("rgn-shared", 2 * scenario);
                }
            }
        }
    }
}
