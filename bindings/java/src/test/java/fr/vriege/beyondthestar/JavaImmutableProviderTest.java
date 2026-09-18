package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeQueryView;
import java.util.concurrent.atomic.AtomicReference;

final class JavaImmutableProviderTest {
    private JavaImmutableProviderTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    @SuppressWarnings("try")
    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var cell = new VoxelCoordinate(1, 1, 1);
        NavigationProvider frozen;
        var escaped = new AtomicReference<VolumeQueryView>();
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1))) {
            frozen = volume.captureProvider();
            var revision = frozen.readVolume(view -> {
                escaped.set(view);
                check(
                        view.voxelSize() == 1
                                && view.dimensions().x() == 8
                                && view.bounds().max().z() == 8,
                        "metadata");
                check(view.contains(cell) && !view.occupied(cell), "empty voxel");
                check(view.voxelCenter(cell).x() == 1.5F && view.clearance(cell, 2) > 0, "geometry");
                try {
                    frozen.close();
                    throw new AssertionError("close during borrow");
                } catch (IllegalStateException expected) {
                }
                var failure = new AtomicReference<Throwable>();
                var thread = new Thread(() -> {
                    try {
                        view.occupied(cell);
                        failure.set(new AssertionError("wrong thread admitted"));
                    } catch (IllegalStateException expected) {
                    } catch (Throwable error) {
                        failure.set(error);
                    }
                });
                thread.start();
                try {
                    thread.join();
                } catch (InterruptedException error) {
                    Thread.currentThread().interrupt();
                    throw new AssertionError(error);
                }
                check(failure.get() == null, "view confinement");
                return view.revision();
            });
            volume.setOccupied(1, 1, 1, true);
            try (var edited = volume.captureProvider()) {
                check(edited.readVolume(v -> v.occupied(cell) && v.revision() != revision), "edited generation");
            }
        }
        try (frozen) {
            check(frozen.readVolume(v -> !v.occupied(cell)), "retained snapshot");
            for (boolean reverse : new boolean[] {false, true}) {
                var a = new Vec3(1.5F, 1.5F, 1.5F);
                var b = new Vec3(6.5F, 6.5F, 6.5F);
                try (var path = frozen.findPath(reverse ? b : a, reverse ? a : b)) {
                    check(path != null, "query");
                }
            }
            try {
                escaped.get().revision();
                throw new AssertionError("escaped view admitted");
            } catch (IllegalStateException expected) {
            }
        }
        try {
            frozen.readVolume(VolumeQueryView::revision);
            throw new AssertionError("closed owner admitted");
        } catch (IllegalStateException expected) {
        }
    }
}
