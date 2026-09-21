package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.world.ResolutionBuildStatus;
import fr.vriege.beyondthestar.navigation.world.ResolutionRegion;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaResolutionTest {
    private JavaResolutionTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    @SuppressWarnings("try")
    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4));
        var fine = ResolutionRegion.configure(
                "détail\u0000montagne",
                bounds,
                s -> s.voxelSize(0.5F)
                        .obstaclePadding(0)
                        .maximumVoxels(1024)
                        .maximumDistanceFieldVoxels(512)
                        .maximumPropagatedDistance(2));
        var coarse = ResolutionRegion.configure(
                "large", new Bounds3(new Vec3(4, 0, 0), new Vec3(8, 4, 4)), s -> s.voxelSize(1));
        var empty = new TriangleMesh(new float[0]);
        var wall =
                new TriangleMesh(new float[] {2.2F, 0, 0, 2.2F, 4, 0, 2.2F, 4, 4, 2.2F, 0, 0, 2.2F, 4, 4, 2.2F, 0, 4});
        NavigationProvider retained;
        try (var runtime = sdk.resolution()) {
            check(runtime.info().regionCount() == 0, "empty publication");
            var result = runtime.rebuild(
                    empty,
                    List.of(fine, coarse),
                    s -> s.maximumRegions(2).maximumConnectionGap(0.001F).rejectOverlaps(true));
            check(result.succeeded() && result.builtRegions() == 2, "build");
            check(runtime.regions().equals(List.of(fine, coarse)), "all policy values and UTF-8 copied");
            var generation = runtime.info().generation();
            retained = runtime.provider(0);
            check(runtime.providerAt(new Vec3(50, 50, 50)).isEmpty(), "outside lookup");
            try (var provider = runtime.providerAt(new Vec3(7, 1, 1)).orElseThrow()) {
                check(provider.readVolume(view -> view.voxelSize() == 1), "coarse grid");
            }
            var a = new Vec3(0.75F, 0.75F, 0.75F);
            var b = new Vec3(7.5F, 0.75F, 0.75F);
            var calls = new AtomicInteger();
            for (boolean reverse : new boolean[] {false, true}) {
                try (var path = runtime.findPath(
                        reverse ? b : a,
                        reverse ? a : b,
                        q -> q.callbacks(p -> p.filter(context -> {
                            if (calls.getAndIncrement() == 0) {
                                try {
                                    runtime.clear();
                                    throw new AssertionError("native reentry accepted");
                                } catch (NativeException expected) {
                                    check(expected.status() == NativeStatus.NOT_READY, "reentry status");
                                }
                                try {
                                    runtime.close();
                                    throw new AssertionError("callback close accepted");
                                } catch (IllegalStateException expected) {
                                }
                            }
                            return true;
                        })))) {
                    check(path.pointCount() >= 2, "route across resolutions");
                }
            }
            check(calls.get() > 0, "common query callbacks");
            check(
                    runtime.rebuild(empty, List.of(fine, coarse), s -> s.maximumRegions(1))
                                    .status()
                            == ResolutionBuildStatus.REGION_BUDGET_EXCEEDED,
                    "region budget");
            check(
                    runtime.rebuild(empty, List.of(fine, fine)).status() == ResolutionBuildStatus.OVERLAPPING_REGIONS,
                    "overlap");
            var impossible = ResolutionRegion.configure("bad", bounds, s -> s.maximumVoxels(1));
            check(
                    runtime.rebuild(empty, List.of(impossible)).status() == ResolutionBuildStatus.BUILD_FAILED,
                    "build failure");
            check(runtime.info().generation() == generation, "rejected publications stable");
            check(runtime.rebuild(wall, List.of(fine, coarse)).succeeded(), "edited geometry");
            try (var thin = runtime.provider(0)) {
                check(thin.readVolume(view -> !view.occupied(new VoxelCoordinate(3, 3, 3))), "unpadded cell");
                var padded = ResolutionRegion.configure(
                        fine.name(), bounds, s -> s.settings(fine.volume()).obstaclePadding(0.6F));
                check(runtime.rebuild(wall, List.of(padded, coarse)).succeeded(), "padding rebuild");
                try (var thick = runtime.provider(0)) {
                    check(thick.readVolume(view -> view.occupied(new VoxelCoordinate(3, 3, 3))), "padding applied");
                }
                check(thin.readVolume(view -> !view.occupied(new VoxelCoordinate(3, 3, 3))), "old publication stable");
            }
            for (boolean reverse : new boolean[] {false, true}) {
                try (var unused = runtime.findPath(reverse ? b : a, reverse ? a : b)) {
                    throw new AssertionError("edited wall ignored");
                } catch (NativeException expected) {
                    check(expected.status() == NativeStatus.NO_PATH, "wall refusal");
                }
            }
            runtime.clear();
            check(runtime.info().regionCount() == 0, "clear");
        }
        try (retained) {
            check(retained.readVolume(view -> !view.occupied(new VoxelCoordinate(4, 3, 3))), "retained old generation");
            try (var path = retained.findPath(new Vec3(0.75F, 0.75F, 0.75F), new Vec3(3.25F, 0.75F, 0.75F))) {
                check(path.pointCount() >= 2, "retained query");
            }
        }
        var noField = VolumeConfig.configure(
                bounds, s -> s.maximumDistanceFieldVoxels(0).maximumPropagatedDistance(0));
        try (var volume = sdk.createVolume(noField);
                var provider = volume.captureProvider()) {
            check(provider.readVolume(view -> view.voxelSize() > 0), "disabled propagation supported");
        }
        System.out.println("Java resolution contracts passed");
    }
}
