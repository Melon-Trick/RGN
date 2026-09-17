package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.providers.ProviderResult;
import fr.vriege.beyondthestar.navigation.providers.ProviderStatus;
import fr.vriege.beyondthestar.navigation.providers.ProviderStrategy;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryFeature;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.QueryServices;
import fr.vriege.beyondthestar.navigation.query.VoxelPolicyOperation;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.List;
import java.util.Set;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

final class JavaQueryServicesTest {
    private JavaQueryServicesTest() {}

    @FunctionalInterface
    private interface QueryRunner {
        NavigationPath run(ProviderStrategy strategy, PathQuery query, Set<QueryFeature> services);
    }

    private static final Bounds3 BOUNDS = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
    private static final PathQuery BASE =
            PathQuery.between(new Vec3(1, 1, 1), new Vec3(6, 6, 6)).withAgentRadius(0);

    private static ProviderResult result() {
        return new ProviderResult(
                ProviderStatus.SUCCESS,
                List.of(
                        new PathPoint(BASE.start(), Vec3.ZERO, Vec3.ZERO, 1, 2),
                        new PathPoint(BASE.goal(), Vec3.ZERO, Vec3.ZERO, 1, 2)),
                9,
                7,
                5,
                1);
    }

    private static QueryPolicyContext context(QueryPolicyOperation operation, float value) {
        return new QueryPolicyContext(1, 23, 5, 2, 3, BASE.start(), BASE.goal(), 4, 9, operation, value);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        test((strategy, query, services) -> {
            try (var provider = sdk.provider(
                    p -> p.domain(1).bounds(BOUNDS).services(services).strategy(strategy))) {
                return provider.findPath(query);
            }
        });
        try (var volume = sdk.createVolume(VolumeConfig.defaults(BOUNDS, 1))) {
            test((strategy, query, services) -> {
                try (var planner =
                        sdk.planners().custom(p -> p.services(services).strategy(strategy))) {
                    return planner.findPath(volume, query);
                }
            });
        }
    }

    private static void test(QueryRunner runner) {
        var calls = new AtomicInteger();
        var query = BASE.withCustomPolicy(c -> {
            calls.incrementAndGet();
            check(
                    c.source() == 23
                            && c.revision() == 5
                            && c.referenceFrame() == 2
                            && c.frameRevision() == 3
                            && c.fromReference() == 4
                            && c.toReference() == 9
                            && c.from().equals(BASE.start())
                            && c.to().equals(BASE.goal()),
                    "context lost");
            return c.operation() == QueryPolicyOperation.FILTER ? 1 : c.defaultValue() + 5;
        });
        Set<QueryFeature> declared = Set.of(QueryFeature.GENERIC_POLICY);
        var escaped = new AtomicReference<QueryServices>();
        ProviderStrategy strategy = request -> {
            var services = request.services().orElseThrow();
            escaped.set(services);
            check(services.availableFeatures().equals(declared), "availability");
            check(services.evaluate(context(QueryPolicyOperation.FILTER, 1)) == 1, "filter");
            check(services.evaluate(context(QueryPolicyOperation.TRAVERSAL_COST, 3)) == 8, "cost");
            check(services.evaluate(context(QueryPolicyOperation.HEURISTIC, 2)) == 7, "heuristic");
            if (request.volume().isPresent()) {
                for (var operation : VoxelPolicyOperation.values()) {
                    float fallback = operation == VoxelPolicyOperation.FILTER ? 1 : 2;
                    check(
                            services.evaluateVoxel(
                                            operation,
                                            new VoxelCoordinate(1, 1, 1),
                                            new VoxelCoordinate(2, 2, 2),
                                            fallback)
                                    == fallback,
                            "voxel fallback");
                }
                services.expanded(new VoxelCoordinate(1, 1, 1), 3);
            }
            var failure = new AtomicReference<Throwable>();
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    services.availableFeatures();
                } catch (Throwable e) {
                    failure.set(e);
                }
            });
            try {
                thread.join();
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                throw new IllegalStateException(e);
            }
            check(failure.get() instanceof IllegalStateException, "foreign thread accessed service");
            return result();
        };
        expectFailure(() -> runner.run(strategy, query, Set.of()));
        check(calls.get() == 0, "undeclared callback invoked");
        try (var path = runner.run(strategy, query, declared)) {
            check(path.pointCount() == 2 && calls.get() == 3, "service count");
        }
        expectFailure(() -> escaped.get().availableFeatures());
        expectFailure(() -> escaped.get().evaluate(context(QueryPolicyOperation.FILTER, 1)));
        ProviderStrategy ignoresError = request -> {
            try {
                request.services().orElseThrow().evaluate(context(QueryPolicyOperation.TRAVERSAL_COST, 3));
            } catch (IllegalStateException expected) {
            }
            return result();
        };
        expectFailure(() -> runner.run(ignoresError, BASE.withCustomPolicy(c -> Float.NaN), declared));
        expectFailure(() -> runner.run(
                ignoresError,
                BASE.withCustomPolicy(c -> {
                    throw new IllegalArgumentException("policy failure");
                }),
                declared));
        ProviderStrategy malformed = request -> {
            try {
                request.services().orElseThrow().evaluate(context(QueryPolicyOperation.TRAVERSAL_COST, Float.NaN));
            } catch (IllegalStateException expected) {
            }
            return result();
        };
        expectFailure(() -> runner.run(malformed, query, declared));
        expectFailure(() -> runner.run(strategy, query, Set.of(QueryFeature.SCRATCH_ADMISSION)));
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void expectFailure(Runnable call) {
        try {
            call.run();
            throw new AssertionError("expected failure");
        } catch (NativeException | IllegalStateException | IllegalArgumentException expected) {
        }
    }
}
