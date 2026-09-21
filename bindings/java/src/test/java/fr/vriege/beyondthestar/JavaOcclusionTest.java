package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.NavigationShape;
import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.world.NavigationOcclusion;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.ArrayList;
import java.util.List;
import java.util.Set;

final class JavaOcclusionTest {
    private JavaOcclusionTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void rejects(NativeStatus status, Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("accepted operation: " + status);
        } catch (NativeException e) {
            check(e.status() == status, "refusal status: " + e.status());
        }
    }

    private static boolean occupied(NavigationVolume volume, VoxelCoordinate cell) {
        try (var provider = volume.captureProvider()) {
            return provider.readVolume(view -> view.occupied(cell));
        }
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var cell = new VoxelCoordinate(1, 1, 1);
        NavigationOcclusion retained;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)), 1));
                var budget = sdk.retainedMemoryBudget(1048576);
                var denied = sdk.retainedMemoryBudget(0)) {
            rejects(NativeStatus.OUT_OF_MEMORY, () -> volume.occlusion(denied));
            retained = volume.occlusion(budget);
            try (var overlap = volume.occlusion(budget)) {
                retained.update(List.of(cell, cell));
                overlap.update(List.of(cell));
                check(
                        retained.info().voxelCount() == 1 && retained.info().volumeId() != 0,
                        "unique cells and identity");
                check(budget.info().usedBytes() > 0 && budget.info().maximumBytes() == 1048576, "budget statistics");
                try (var old = volume.captureProvider()) {
                    retained.clear();
                    check(occupied(volume, cell), "overlap survives first clear");
                    overlap.clear();
                    check(!occupied(volume, cell), "last removal frees cells");
                    check(old.readVolume(view -> view.occupied(cell)), "captured blocked generation retained");
                }
                var pose = NavigationTransform.at(new Vec3(1.5F, 1.5F, 1.5F));
                retained.updateShape(NavigationShape.sphere(.49F), pose, 64);
                check(retained.voxels().equals(List.of(cell)), "sphere");
                retained.updateShape(NavigationShape.capsule(.49F, 1, Vec3.UP), pose, 64);
                check(
                        Set.copyOf(retained.voxels())
                                .equals(Set.of(cell, new VoxelCoordinate(1, 1, 0), new VoxelCoordinate(1, 1, 2))),
                        "capsule");
                var box = NavigationShape.orientedBox(new Vec3(.49F, 1.49F, .49F), Vec3.FORWARD, Vec3.UP);
                var rotated = pose.translation(pose.translation())
                        .forward(new Vec3(0, 1, 0))
                        .up(Vec3.UP);
                var before = Set.copyOf(retained.voxels());
                rejects(NativeStatus.NOT_READY, () -> retained.updateShape(box, rotated, 1));
                check(Set.copyOf(retained.voxels()).equals(before), "raster refusal atomic");
                retained.updateShape(box, rotated, 64);
                check(
                        Set.copyOf(retained.voxels())
                                .equals(Set.of(cell, new VoxelCoordinate(0, 1, 1), new VoxelCoordinate(2, 1, 1))),
                        "rotated box");
                rejects(NativeStatus.INVALID_ARGUMENT, () -> retained.updateShape(box, rotated.forward(Vec3.UP), 64));
                rejects(NativeStatus.NOT_READY, () -> retained.update(List.of(new VoxelCoordinate(-1, 0, 0))));
            }
        }
        try (retained) {
            retained.update(List.of(cell));
            check(retained.voxels().equals(List.of(cell)), "volume and ledger owners closed");
            retained.clear();
        }
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1));
                var budget = sdk.retainedMemoryBudget(4096);
                var obstacle = volume.occlusion(budget)) {
            obstacle.update(List.of(cell));
            var before = obstacle.voxels();
            var all = new ArrayList<VoxelCoordinate>();
            for (int z = 0; z < 8; z++)
                for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) all.add(new VoxelCoordinate(x, y, z));
            rejects(NativeStatus.OUT_OF_MEMORY, () -> obstacle.update(all));
            check(obstacle.voxels().equals(before) && occupied(volume, cell), "admission refusal preserves ownership");
            check(budget.info().usedBytes() <= budget.info().maximumBytes(), "ledger bounded");
            obstacle.clear();
            check(!occupied(volume, cell), "clear after refusal");
        }
        System.out.println("Java autonomous occlusion contracts passed");
    }
}
