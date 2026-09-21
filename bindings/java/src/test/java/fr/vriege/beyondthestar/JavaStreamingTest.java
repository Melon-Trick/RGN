package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.events.NavigationEvent;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.ChunkLoadRequest;
import fr.vriege.beyondthestar.navigation.world.NavigationSnapshot;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

final class JavaStreamingTest {
    private JavaStreamingTest() {}

    // This regression intentionally attempts reentrant close inside the resource's own callback.
    @SuppressWarnings("try")
    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        admissionPriority(sdk);
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        var escaped = new AtomicReference<ChunkLoadRequest>();
        NavigationSnapshot retained;
        try (var events = sdk.events(32);
                var streaming = sdk.streaming(
                        s -> s.maximumLoadedChunks(1).memoryBudgetBytes(4096).events(events))) {
            streaming.register(7, bounds, 1000, request -> {
                escaped.set(request);
                try {
                    streaming.clear();
                    throw new AssertionError("reentrant mutation accepted");
                } catch (NativeException expected) {
                }
                try {
                    streaming.close();
                    throw new AssertionError("reentrant close accepted");
                } catch (IllegalStateException expected) {
                }
                try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                        var chunk = sdk.chunk(List.of(volume))) {
                    request.complete(chunk);
                }
            });
            long invoker = streaming.addInvoker(new Vec3(4, 4, 4), 1, 2);
            streaming.update();
            check(Arrays.equals(streaming.loadedChunks(), new long[] {7}), "loaded IDs");
            check(streaming.stats().loadedVolumes() == 1, "published volume");
            retained = streaming.captureSnapshot();
            try {
                escaped.get().complete(null);
                throw new AssertionError("escaped request accepted");
            } catch (IllegalStateException expected) {
            }
            streaming.updateInvoker(invoker, new Vec3(9, 4, 4), 1, 2);
            streaming.update();
            check(streaming.stats().loadedChunks() == 1, "unload hysteresis");
            streaming.updateInvoker(invoker, new Vec3(12, 4, 4), 1, 2);
            streaming.update();
            check(streaming.loadedChunks().length == 0, "unload");
            check(
                    events.drain(32).stream().anyMatch(e -> e.payload() instanceof NavigationEvent.Chunk),
                    "chunk events");
            streaming.unregister(7);
            var attempts = new AtomicInteger();
            streaming.register(8, bounds, 1000, r -> {
                if (attempts.getAndIncrement() == 0) throw new IllegalArgumentException("loader failure");
                try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                        var chunk = sdk.chunk(List.of(volume))) {
                    r.complete(chunk);
                }
            });
            streaming.updateInvoker(invoker, new Vec3(4, 4, 4), 1, 2);
            try {
                streaming.update();
                throw new AssertionError("loader exception lost");
            } catch (IllegalStateException expected) {
                check(expected.getCause() instanceof IllegalArgumentException, "loader exception cause");
            }
            check(streaming.stats().failedLoadCount() == 1, "failure accounting");
            streaming.update();
            check(
                    streaming.stats().loadedChunks() == 1 && streaming.stats().failedLoadCount() == 1,
                    "successful retry retained an earlier callback failure");
            streaming.unregister(8);
            streaming.removeInvoker(invoker);
        }
        try (retained;
                var path =
                        retained.findPath(PathQuery.between(new Vec3(1.5F, 1.5F, 1.5F), new Vec3(6.5F, 6.5F, 6.5F)))) {
            check(path.pointCount() > 1, "snapshot survives streaming close");
        }
    }

    private static void admissionPriority(BeyondTheStars sdk) {
        var near = new Bounds3(new Vec3(4, 0, 0), new Vec3(6, 2, 2));
        var far = new Bounds3(new Vec3(20, 0, 0), new Vec3(22, 2, 2));
        var calls = new ArrayList<Long>();
        try (var stream = sdk.streaming(s -> s.maximumLoadedChunks(1).memoryBudgetBytes(64))) {
            for (long id : new long[] {9, 7, 3}) {
                var bounds = id == 9 ? far : near;
                stream.register(id, bounds, 16, request -> {
                    calls.add(id);
                    if (id == 3) return;
                    try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                            var chunk = sdk.chunk(List.of(volume))) {
                        request.complete(chunk);
                    }
                });
            }
            stream.addInvoker(new Vec3(0, 1, 1), 100, 110);
            stream.addInvoker(new Vec3(19, 1, 1), 0, 0);
            stream.update();
            check(calls.equals(List.of(3L, 7L)), "native priority and fallback order through Java");
            check(Arrays.equals(stream.loadedChunks(), new long[] {7}), "failed nearest load must not block admission");
            check(
                    stream.stats().failedLoadCount() == 1 && stream.stats().estimatedLoadedBytes() == 16,
                    "failure and residency accounting through Java");
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
