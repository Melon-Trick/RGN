package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.providers.ProviderRequest;
import fr.vriege.beyondthestar.navigation.providers.ProviderResult;
import fr.vriege.beyondthestar.navigation.providers.ProviderStatus;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.policy.HierarchyPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.KinematicPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.PathHeuristic;
import fr.vriege.beyondthestar.navigation.query.policy.PathPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.PostProcessPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.SearchPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TrajectoryPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TraversalPolicy;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;

final class JavaProviderTest {
    private JavaProviderTest() {}

    private static final Bounds3 BOUNDS = new Bounds3(new Vec3(0, 0, 0), new Vec3(10, 10, 10));
    private static final Vec3 START = new Vec3(1, 1, 1), GOAL = new Vec3(8, 8, 8);

    private static ProviderResult result(ProviderRequest request) {
        var q = request.query();
        return new ProviderResult(
                ProviderStatus.SUCCESS,
                List.of(
                        new PathPoint(q.start(), Vec3.ZERO, Vec3.ZERO, 2, 3),
                        new PathPoint(q.goal(), Vec3.ZERO, Vec3.ZERO, 2, 3)),
                12,
                17,
                19,
                2);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var observed = new AtomicReference<ProviderRequest>();
        var revision = new AtomicLong(7);
        var query = new PathQuery(
                START,
                GOAL,
                .125f,
                SearchAlgorithm.DIJKSTRA,
                333,
                .7f,
                .9f,
                0,
                false,
                3,
                new Vec3(1, 0, 0),
                1,
                .8f,
                .6f,
                true,
                new PathPolicy(
                        new SearchPolicy(PathHeuristic.MANHATTAN, .75f, 18),
                        new TraversalPolicy(.3f),
                        new PostProcessPolicy(false, .12f, .3f, 25),
                        new TrajectoryPolicy(7, 3),
                        new HierarchyPolicy(false, 12, 99),
                        new KinematicPolicy(1.5f, 1.7f, true, new Vec3(0, 1, 0), .25f)));
        try (var engine = sdk.createNavigationEngine()) {
            var provider = sdk.provider(p -> p.name("Java provider")
                    .domain(1)
                    .bounds(BOUNDS)
                    .revision(revision::get)
                    .strategy(request -> {
                        observed.set(request);
                        check(!request.cancelled(), "unexpected cancellation");
                        check(request.remainingNanoseconds() == Long.MAX_VALUE, "unexpected deadline");
                        return result(request);
                    }));
            try (provider) {
                try (var path = provider.findPath(query)) {
                    check(path.pointCount() == 2, "writer lost points");
                }
                check(observed.get().query().equals(query), "complete policy roundtrip");
                expectFailure(() -> observed.get().cancelled());
                var region = engine.addProvider(provider);
                check(engine.queryCapabilities(region).nativeAlgorithms().isEmpty(), "unknown capabilities guessed");
            }
            expectFailure(() -> provider.findPath(query));
            // Engine still retains the callback independently of the closed Java handle.
        }
        var calls = new AtomicInteger();
        for (boolean failAfter : new boolean[] {false, true}) {
            calls.set(0);
            try (var provider = sdk.provider(p -> p.domain(1)
                    .bounds(BOUNDS)
                    .revision(() -> {
                        if (!failAfter || calls.get() > 0) throw new IllegalStateException("revision failure");
                        return 7;
                    })
                    .strategy(r -> {
                        calls.incrementAndGet();
                        return result(r);
                    }))) {
                expectFailure(() -> provider.findPath(query));
            }
        }
        try (var provider = sdk.provider(
                p -> p.domain(1).bounds(BOUNDS).revision(revision::get).strategy(r -> {
                    revision.incrementAndGet();
                    return result(r);
                }))) {
            expectFailure(() -> provider.findPath(query));
        }
        try (var provider = sdk.provider(p -> p.domain(1).bounds(BOUNDS).strategy(r -> {
            throw new IllegalArgumentException("query failure");
        }))) {
            expectFailure(() -> provider.findPath(query));
        }
        NavigationProvider[] current = new NavigationProvider[1];
        current[0] = sdk.provider(p -> p.domain(1).bounds(BOUNDS).strategy(r -> {
            current[0].close();
            return result(r);
        }));
        try (var provider = current[0]) {
            expectFailure(() -> provider.findPath(query));
            check(!provider.isClosed(), "reentrant close destroyed provider");
        }
        try (var provider = sdk.provider(p -> p.domain(1).bounds(BOUNDS).strategy(JavaProviderTest::result));
                var other = BeyondTheStars.loadDefault().createNavigationEngine()) {
            expectFailure(() -> other.addProvider(provider));
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void expectFailure(Runnable call) {
        try {
            call.run();
            throw new AssertionError("failure expected");
        } catch (NativeException | IllegalArgumentException | IllegalStateException expected) {
        }
    }
}
