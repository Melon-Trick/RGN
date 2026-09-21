package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.world.SpatialQueries;
import fr.vriege.beyondthestar.navigation.world.SpatialQueryConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.HashSet;
import java.util.List;

final class JavaSpatialQueriesTest {
    private JavaSpatialQueriesTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void rejects(NativeStatus status, Runnable call) {
        try {
            call.run();
            throw new AssertionError("accepted " + status);
        } catch (NativeException failure) {
            check(failure.status() == status, "actual " + failure.status());
        }
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4));
        var blocked = new Vec3(1.25F, 1.25F, 1.25F);
        var free = new Vec3(2.25F, 2.25F, 2.25F);
        var outside = new Vec3(-20, -20, -20);
        var inputs = List.of(blocked, free, outside);
        var config = SpatialQueryConfig.configure(s -> s.agentRadius(.1F)
                .maximumProjectionDistance(2)
                .maximumVisitedVoxels(500)
                .randomAttemptBudget(200)
                .randomSeed(-1)
                .scratchBudget(null));
        check(SpatialQueryConfig.defaults().randomSeed() == 0x4254534E41565155L, "shared historical seed");
        SpatialQueries retained;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, .5F));
                var provider = volume.captureProvider();
                var live = volume.spatialQueries();
                var denied = sdk.retainedMemoryBudget(0);
                var budget = sdk.retainedMemoryBudget(1048576)) {
            retained = provider.spatialQueries();
            volume.setOccupied(2, 2, 2, true);
            check(retained.navigable(blocked) && !live.navigable(blocked), "immutable capture versus live edits");
            check(live.navigableBatch(inputs, .1F).equals(List.of(false, true, false)), "ordered batch");
            check(!live.navigable(free, 5) && !live.navigable(free, Float.NaN), "radius semantics");
            var batch = live.projectBatch(inputs, config);
            check(live.navigableBatch(inputs).equals(live.navigableBatch(inputs, 0)), "default batch radius");
            check(live.projectBatch(inputs).equals(live.projectBatch(inputs, s -> {})), "batch setup defaults");
            for (int i = 0; i < inputs.size(); i++)
                check(batch.get(i).equals(live.project(inputs.get(i), config)), "scalar batch parity");
            var projection = batch.get(0).orElseThrow();
            check(live.navigable(projection.position(), .1F) && projection.distance() == .5F, "obstacle projection");
            check(batch.get(1).orElseThrow().voxel().equals(new VoxelCoordinate(4, 4, 4)), "source cell");
            check(batch.get(2).isEmpty(), "missing preserved in batch");
            check(live.project(blocked, s -> s.maximumProjectionDistance(0)).isEmpty(), "range limit");
            var random = live.randomNavigable(bounds, 12, config);
            check(random.size() == 12 && new HashSet<>(random).size() == 12, "unique sample count");
            check(random.equals(live.randomNavigable(bounds, 12, config)), "deterministic seed");
            check(!random.equals(live.randomNavigable(bounds, 12, s -> s.randomSeed(42))), "seed changes samples");
            check(
                    live.randomNavigable(bounds, 12, s -> s.randomAttemptBudget(1))
                                    .size()
                            <= 1,
                    "attempt budget");
            check(
                    live.randomNavigable(bounds, 0).isEmpty()
                            && live.projectBatch(List.of(), config).isEmpty()
                            && live.navigableBatch(List.of(), 0).isEmpty(),
                    "empty operations");
            rejects(NativeStatus.BUDGET_EXCEEDED, () -> live.project(blocked, s -> s.scratchBudget(denied)));
            rejects(
                    NativeStatus.BUDGET_EXCEEDED,
                    () -> live.projectBatch(inputs, SpatialQueryConfig.configure(s -> s.scratchBudget(denied))));
            check(denied.info().usedBytes() == 0, "failure releases scratch");
            check(
                    live.project(blocked, s -> s.scratchBudget(budget)).equals(live.project(blocked)),
                    "admitted scratch parity");
            check(budget.info().usedBytes() == 0, "success releases scratch");
            var closedBudget = sdk.retainedMemoryBudget(1024);
            var closedConfig = SpatialQueryConfig.configure(s -> s.scratchBudget(closedBudget));
            closedBudget.close();
            try {
                live.project(blocked, closedConfig);
                throw new AssertionError("closed scratch ledger accepted");
            } catch (IllegalStateException expected) {
                check(expected.getMessage().contains("closed"), "closed budget diagnostic");
            }
            volume.setOccupied(2, 2, 2, false);
            check(live.navigable(blocked), "subsequent live edit");
        }
        try (retained) {
            check(retained.navigable(blocked), "source handles closed");
        }
        try (var host = sdk.provider(
                p -> p.domain(NavigationDomains.VOLUME).bounds(bounds).strategy(request -> {
                    throw new AssertionError("no route query expected");
                }))) {
            rejects(NativeStatus.NOT_SUPPORTED, () -> host.spatialQueries().close());
        }
        System.out.println("Java spatial query contracts passed");
    }
}
