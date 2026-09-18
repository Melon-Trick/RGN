package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaSurfaceStreamingTest {
    private JavaSurfaceStreamingTest() {}

    static TriangleMesh plane(float z) {
        return new TriangleMesh(new float[] {0, 0, z, 8, 0, z, 8, 8, z, 0, 0, z, 8, 8, z, 0, 8, z});
    }

    static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    @SuppressWarnings("try") // Deliberately test close during the active loader callback.
    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 0));
        var start = new Vec3(1, 1, 0);
        var goal = new Vec3(7, 7, 0);
        var builds =
                SurfaceNavigationConfig.configure(s -> s.maximumTriangles(16).maximumEdges(64));
        NavigationProvider retained;
        try (var stream = sdk.surfaceStreaming(s -> s.maximumLoadedTiles(1)
                .memoryBudgetBytes(128)
                .transitions(t -> t.maximumGap(0.1F)
                        .endpointInset(0.01F)
                        .baseTraversalCost(0)
                        .costPerUnit(1)
                        .maximumProviderPairs(8)
                        .maximumGeneratedTransitions(8)
                        .action(0)
                        .bidirectional(true)
                        .validateEndpoints(true)
                        .requireMatchingDomains(true)))) {
            var calls = new AtomicInteger();
            stream.register(1, bounds, 64, builds, () -> {
                if (calls.getAndIncrement() == 0) throw new IllegalArgumentException("host load failure");
                try {
                    stream.clear();
                    throw new AssertionError("callback reentry accepted");
                } catch (NativeException expected) {
                }
                try {
                    stream.close();
                    throw new AssertionError("callback closed owner");
                } catch (IllegalStateException expected) {
                }
                return plane(0);
            });
            long invoker = stream.addInvoker(new Vec3(4, 4, 0), 1, 2);
            try {
                stream.update();
                throw new AssertionError("callback exception lost");
            } catch (IllegalStateException expected) {
                check(
                        expected.getCause() instanceof IllegalArgumentException
                                && expected.getCause().getMessage().equals("host load failure"),
                        "original exception");
            }
            check(stream.stats().failedBuildCount() == 1, "failed callback accounted");
            stream.update();
            check(stream.stats().loadedTiles() == 1 && stream.stats().loadedBytes() == 64, "residency");
            retained = stream.tile(1);
            try {
                retained.readVolume(view -> view.revision());
                throw new AssertionError("Surface impersonated volume view");
            } catch (NativeException expected) {
                check(expected.status() == NativeStatus.NOT_SUPPORTED, "explicit unsupported view");
            }
            for (boolean reverse : new boolean[] {false, true}) {
                try (var path = stream.findPath(reverse ? goal : start, reverse ? start : goal, q -> q.radius(0))) {
                    check(path.pointCount() >= 2 && path.corridorCount() > 0, "native Surface route and corridor");
                }
            }
            try (var unused = stream.findPath(start, goal, q -> q.radius(0.4F))) {
                throw new AssertionError("unsupported body accepted");
            } catch (NativeException expected) {
            }
            try {
                stream.rebuild(1, new TriangleMesh(new float[0]));
                throw new AssertionError("empty replacement accepted");
            } catch (NativeException expected) {
            }
            stream.rebuild(1, plane(1));
            check(stream.project(new Vec3(3, 3, 0.5F)).orElseThrow().position().z() == 1, "edited generation");
            stream.updateInvoker(invoker, new Vec3(9, 4, 0), 1, 2);
            stream.update();
            check(stream.stats().loadedTiles() == 1, "hysteresis");
            stream.removeInvoker(invoker);
            stream.update();
            check(stream.stats().loadedTiles() == 0, "unload");
            check(stream.project(start).isEmpty(), "empty projection");
            stream.unregister(1);
            stream.clear();
        }
        try (retained;
                var path = retained.findPath(start, goal, q -> q.radius(0))) {
            check(path.pointCount() >= 2, "retained old generation after close");
        }
        try (var stream = sdk.surfaceStreaming(s -> s.maximumLoadedTiles(1).memoryBudgetBytes(1))) {
            stream.register(1, bounds, 2, builds, () -> {
                throw new AssertionError("over-budget loader invoked");
            });
            stream.addInvoker(start, 1, 1);
            stream.update();
            check(stream.stats().loadedTiles() == 0, "budget admission before load");
        }
        System.out.println("Java Surface streaming contracts passed");
    }
}
