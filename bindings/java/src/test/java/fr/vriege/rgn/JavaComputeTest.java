package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.SearchAlgorithm;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.world.ComputeBackend;
import fr.vriege.rgn.navigation.world.IncrementalAlgorithm;
import fr.vriege.rgn.navigation.world.TopologyNode;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.List;

final class JavaComputeTest {
    private JavaComputeTest() {}

    @SuppressWarnings("try")
    static void run() {
        var sdk = RGN.loadDefault();
        check(
                sdk.computeCapabilities(ComputeBackend.VULKAN, IncrementalAlgorithm.REVERSE_LPA)
                                .status()
                        == NativeStatus.NOT_SUPPORTED,
                "GPU LPA is explicitly unsupported");
        for (var backend : ComputeBackend.values()) {
            var capabilities = sdk.computeCapabilities(backend, IncrementalAlgorithm.BATCH_BELLMAN_FORD);
            try (var graph = sdk.connectivity()) {
                graph.rebuild(
                        List.of(
                                new TopologyNode(1, new Bounds3(Vec3.ZERO, new Vec3(1, 1, 1))),
                                new TopologyNode(2, new Bounds3(new Vec3(1, 0, 0), new Vec3(2, 1, 1)))),
                        0);
                if (capabilities.status() == NativeStatus.NOT_SUPPORTED) {
                    boolean refused = false;
                    try (var ignored = graph.incremental(c ->
                            c.algorithm(IncrementalAlgorithm.BATCH_BELLMAN_FORD).computeBackend(backend))) {
                        throw new AssertionError("unavailable GPU must not fall back");
                    } catch (NativeException error) {
                        refused = error.status() == NativeStatus.NOT_SUPPORTED;
                    }
                    check(refused, "creation agrees with capability refusal");
                    continue;
                }
                check(capabilities.binary64Costs(), "binary64 arithmetic");
                if (backend == ComputeBackend.VULKAN) check(capabilities.hardware(), "real GPU required");
                try (var routes = graph.incremental(c -> c.algorithm(IncrementalAlgorithm.BATCH_BELLMAN_FORD)
                        .computeBackend(backend)
                        .maximumExpansions(20))) {
                    routes.refresh(2);
                    check(routes.find(1).route().orElseThrow().nodes().equals(List.of(1L, 2L)), "native route");
                    check(routes.flowField().entries().getFirst().cost() == 1, "exact native field");
                    check(routes.info().expandedNodes() == 0, "ready field retained");
                }
            }
            var query = PathQuery.between(
                    new Vec3(.5F, .5F, .5F),
                    new Vec3(3.5F, 3.5F, 3.5F),
                    c -> c.algorithm(SearchAlgorithm.DIJKSTRA).radius(.1F));
            try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)), 1));
                    var provider = volume.captureProvider();
                    var budget = sdk.retainedMemoryBudget(8 * 1024 * 1024);
                    var routes = provider.flowField(c -> c.algorithm(IncrementalAlgorithm.BATCH_BELLMAN_FORD)
                            .computeBackend(backend)
                            .memoryBudget(budget)
                            .maximumExpansions(10000));
                    var path = routes.findPath(query)) {
                check(path.pointCount() > 1, "provider materializes native compute route");
                check(routes.flowField(query).entries().size() == 64, "fine terrain field through ABI");
            }
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
