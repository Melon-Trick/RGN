package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.inspection.InspectionConfig;
import fr.vriege.beyondthestar.navigation.inspection.InspectionLayer;
import fr.vriege.beyondthestar.navigation.inspection.InspectionPrimitive;
import fr.vriege.beyondthestar.navigation.inspection.NavigationInspection;
import fr.vriege.beyondthestar.navigation.query.QueryCapabilities;
import fr.vriege.beyondthestar.navigation.query.QueryFeature;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.HashSet;
import java.util.Set;

/** Exercises the real C dispatch and shared marshaller for every supported domain. */
final class JavaInspectionTest {
    private JavaInspectionTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var volumeCapabilities = sdk.queryCapabilities(NavigationDomains.VOLUME);
        require(
                volumeCapabilities.support(SearchAlgorithm.KINEMATIC_A_STAR) == QueryCapabilities.Support.SUPPORTED,
                "Volume kinematic capability lost across FFM");
        require(
                volumeCapabilities.support(QueryFeature.SCRATCH_ADMISSION) == QueryCapabilities.Support.ADAPTED,
                "partial scratch coverage must not be advertised as complete admission");
        var bounds = new Bounds3(new Vec3(-4, -4, -2), new Vec3(4, 4, 4));
        var layers = new HashSet<>(Set.of(InspectionLayer.OCCUPIED_CELLS));
        var config = InspectionConfig.configure(c -> c.layers(layers).maximumPrimitives(1));
        layers.clear();
        NavigationInspection retained;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 0.5F));
                var engine = sdk.createNavigationEngine()) {
            volume.setOccupied(1, 2, 3, true);
            volume.setOccupied(3, 2, 3, true);
            retained = volume.inspect(config);
            require(retained.domain() == NavigationDomains.VOLUME, "volume identity");
            require(
                    retained.primitives().size() == 1 && retained.truncated().contains(InspectionLayer.OCCUPIED_CELLS),
                    "native capture cap");
            var box = retained.primitives().getFirst();
            require(
                    box.kind() == InspectionPrimitive.Kind.BOX && box.points().size() == 8,
                    "box geometry must cross FFM");
            require(
                    Math.abs(box.points().get(1).x() - box.points().getFirst().x() - 0.5F) < 0.0001F,
                    "voxel scale must cross FFM");
            var region = engine.addVolume(volume);
            var denied = volume.inspect(
                    c -> c.layers(Set.of(InspectionLayer.REGIONS)).maximumWorkItems(0));
            require(
                    denied.status() == NavigationInspection.Status.BUDGET_EXCEEDED
                            && denied.workItems() == 0
                            && denied.primitives().isEmpty(),
                    "work admission must cross the builder and FFM");
            var regions = volume.inspect(
                    c -> c.layers(Set.of(InspectionLayer.REGIONS)).maximumScratchBytes(0));
            require(
                    regions.status() == NavigationInspection.Status.SUCCESS
                            && !regions.primitives().isEmpty()
                            && regions.workItems() > 0
                            && regions.primitives().stream().allMatch(p -> p.region() != 0),
                    "native free regions and work telemetry must cross FFM");
            require(engine.inspect(region, config).equals(retained), "Engine adapter changed native evidence");
            var metadata = engine.inspect(region, c -> c.maximumPrimitives(0));
            require(
                    metadata.primitives().isEmpty() && metadata.available().contains(InspectionLayer.PARTITIONS),
                    "metadata-only callback must preserve capabilities");
            volume.setOccupied(1, 2, 3, false);
            require(volume.inspect().revision() != retained.revision(), "mutation revision");
        }
        require(retained.primitives().size() == 1, "snapshot must outlive all native owners");
        try {
            retained.primitives().clear();
            throw new AssertionError("mutable snapshot");
        } catch (UnsupportedOperationException expected) {
            // The returned snapshot owns immutable Java values.
        }
        var plane = new TriangleMesh(new float[] {-3, -3, 0, 3, -3, 0, 3, 3, 0, -3, -3, 0, 3, 3, 0, -3, 3, 0});
        try (var engine = sdk.createNavigationEngine()) {
            var surface = engine.geometry().surface(plane, c -> {});
            require(
                    engine.queryCapabilities(surface).equals(sdk.queryCapabilities(NavigationDomains.SURFACE)),
                    "Engine must return the registered Surface declaration");
            require(
                    engine.queryCapabilities(surface).support(QueryFeature.AGENT_RADIUS)
                            == QueryCapabilities.Support.UNAVAILABLE,
                    "Surface must not claim body clearance");
            var capture = engine.inspect(surface);
            require(
                    capture.domain() == NavigationDomains.SURFACE
                            && capture.primitives().size() == 5
                            && capture.available().contains(InspectionLayer.REGIONS),
                    "Surface graph and triangles must use common inspection");
            var denied = engine.inspect(
                    surface, c -> c.layers(Set.of(InspectionLayer.REGIONS)).maximumScratchBytes(0));
            require(
                    denied.status() == NavigationInspection.Status.BUDGET_EXCEEDED
                            && denied.primitives().isEmpty()
                            && denied.truncated().contains(InspectionLayer.REGIONS),
                    "Surface scratch admission must cross FFM without partial component labels");
            require(
                    !capture.supported().contains(InspectionLayer.OCCUPIED_CELLS),
                    "Surface must not fabricate occupied voxels");
            if (JavaBindingTestSuite.groundAvailable(sdk)) {
                var ground = engine.geometry()
                        .ground(
                                plane,
                                bounds,
                                c -> c.agentRadius(0.25F)
                                        .maximumGeneratedLinks(0)
                                        .maximumInspectionCells(1));
                var raster = engine.inspect(ground, config);
                var capabilities = engine.queryCapabilities(ground);
                require(
                        capabilities.equals(sdk.queryCapabilities(NavigationDomains.GROUND))
                                && capabilities.support(SearchAlgorithm.LAZY_THETA_STAR)
                                        == QueryCapabilities.Support.ADAPTED
                                && capabilities.support(SearchAlgorithm.KINEMATIC_A_STAR)
                                        == QueryCapabilities.Support.UNAVAILABLE,
                        "Ground native/adapted/refused algorithms must cross FFM");
                require(
                        raster.status() == NavigationInspection.Status.SUCCESS
                                && raster.domain() == NavigationDomains.GROUND
                                && raster.primitives().size() == 1
                                && raster.truncated().contains(InspectionLayer.OCCUPIED_CELLS),
                        "Ground retention setting must survive the builder, ABI and inspection");
            }
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
