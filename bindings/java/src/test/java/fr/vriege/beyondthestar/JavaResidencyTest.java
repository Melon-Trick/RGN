package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.world.ResidencyConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.Arrays;
import java.util.List;

final class JavaResidencyTest {
    private JavaResidencyTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        try (var volume = sdk.streaming(s -> s.maximumLoadedChunks(2).memoryBudgetBytes(32));
                var surface = sdk.surfaceStreaming(s -> s.maximumLoadedTiles(2).memoryBudgetBytes(32))) {
            for (long id = 1; id <= 3; ++id) {
                float x = (id - 1) * 10;
                var bounds = new Bounds3(new Vec3(x, 0, 0), new Vec3(x + 2, 2, 2));
                volume.register(id, bounds, 16, request -> {
                    try (var v = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                            var chunk = sdk.chunk(List.of(v))) {
                        request.complete(chunk);
                    }
                });
                surface.register(
                        id,
                        bounds,
                        16,
                        SurfaceNavigationConfig.defaults(),
                        () -> new TriangleMesh(
                                new float[] {x, 0, 0, x + 2, 0, 0, x + 2, 2, 0, x, 0, 0, x + 2, 2, 0, x, 2, 0}));
            }
            long vi = volume.addInvoker(new Vec3(1, 1, 1), 0, 1);
            long si = surface.addInvoker(new Vec3(1, 1, 1), 0, 1);
            volume.residency(s -> s.predictionSeconds(2)
                    .retentionDistance(0)
                    .rebuildCostWeight(1)
                    .evictUnderPressure(true));
            surface.residency(s -> s.predictionSeconds(2)
                    .retentionDistance(0)
                    .rebuildCostWeight(1)
                    .evictUnderPressure(true));
            volume.invokerVelocity(vi, new Vec3(10, 0, 0));
            surface.invokerVelocity(si, new Vec3(10, 0, 0));
            volume.update();
            surface.update();
            check(Arrays.equals(volume.loadedChunks(), new long[] {1, 2}), "predicted Volume admission");
            try (var retained = surface.tile(2)) {
                volume.residencyHint(2, s -> s.pinned(true).rebuildCostMs(100));
                surface.residencyHint(2, s -> s.pinned(true).rebuildCostMs(100));
                volume.updateInvoker(vi, new Vec3(21, 1, 1), 0, 1);
                surface.updateInvoker(si, new Vec3(21, 1, 1), 0, 1);
                volume.update();
                surface.update();
                check(Arrays.equals(volume.loadedChunks(), new long[] {2, 3}), "pin retains corridor terrain");
                volume.residencyHint(2, s -> s.pinned(false).rebuildCostMs(0));
                surface.residencyHint(2, s -> s.pinned(false).rebuildCostMs(0));
                volume.invokerVelocity(vi, Vec3.ZERO);
                surface.invokerVelocity(si, Vec3.ZERO);
                volume.update();
                surface.update();
                check(Arrays.equals(volume.loadedChunks(), new long[] {3}), "released pin unloads");
                check(
                        surface.stats().loadedTiles() == 1 && surface.stats().loadedBytes() == 16,
                        "Surface quota and unload match Volume");
                check(retained.info().valid(), "retained source survives eviction");
            }
        }
        try {
            ResidencyConfig.configure(s -> s.predictionSeconds(Float.NaN));
            throw new AssertionError("NaN policy accepted");
        } catch (IllegalArgumentException expected) {
        }
        System.out.println("Java shared residency contracts passed");
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
