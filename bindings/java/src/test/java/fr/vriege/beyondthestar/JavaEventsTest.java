package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.events.NavigationEvent;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.time.Duration;
import java.util.EnumSet;

final class JavaEventsTest {
    private JavaEventsTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        try (var events = sdk.events(2);
                var registry = sdk.planners().registry(events);
                var planner = sdk.planners().builtin(SearchAlgorithm.A_STAR)) {
            var first = registry.register(planner);
            registry.unregister(first);
            registry.register(planner);
            var stats = events.stats();
            check(stats.buffered() == 2 && stats.published() == 3 && stats.dropped() == 1, "event pressure accounting");
            check(events.drain(0).isEmpty() && events.stats().buffered() == 2, "zero drain mutated stream");
            var data = events.drain(10);
            check(data.size() == 2 && data.get(0).sequence() == 2 && data.get(1).sequence() == 3, "sequence/order");
            check(
                    data.get(0).payload() instanceof NavigationEvent.Registry r
                            && r.phase() == NavigationEvent.RegistryPhase.UNREGISTERED
                            && r.kind() == NavigationEvent.RegistryKind.PLANNER,
                    "registry event decode");
            check(events.stats().buffered() == 0, "drain did not remove events");
        }
        try (var events = sdk.events(32);
                var world = sdk.createWorld();
                var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1))) {
            world.addVolume(volume);
            try (var snapshot = world.captureSnapshot();
                    var scheduler = sdk.createScheduler(new SchedulerConfig(1, 8), events)) {
                try (var request = scheduler.submit(
                        snapshot,
                        AsyncPathQuery.of(PathQuery.between(new Vec3(1.5F, 1.5F, 1.5F), new Vec3(6.5F, 6.5F, 6.5F))))) {
                    check(request.await(Duration.ofSeconds(5)), "scheduler timeout");
                }
            }
            var phases = EnumSet.noneOf(NavigationEvent.QueryPhase.class);
            long previous = 0;
            boolean success = false;
            for (var event : events.drain(32)) {
                check(event.sequence() > previous, "event sequence regressed");
                previous = event.sequence();
                check(event.payload() instanceof NavigationEvent.Query, "wrong scheduler event");
                var query = (NavigationEvent.Query) event.payload();
                phases.add(query.phase());
                success |= query.outcome().orElse(null) == NavigationEvent.PathOutcome.SUCCESS;
            }
            check(
                    phases.containsAll(EnumSet.of(
                                    NavigationEvent.QueryPhase.SUBMITTED,
                                    NavigationEvent.QueryPhase.STARTED,
                                    NavigationEvent.QueryPhase.FINISHED))
                            && success,
                    "scheduler lifecycle events absent");
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
