package fr.vriege.beyondthestar.platform.minecraft.fabric.render.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldArrow;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldBox;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldLine;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldMarker;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPolyline;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPrimitive;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldTriangle;
import java.util.Objects;
import java.util.function.Supplier;
import net.fabricmc.fabric.api.client.rendering.v1.world.WorldRenderEvents;
import net.minecraft.gizmos.GizmoProperties;
import net.minecraft.gizmos.GizmoStyle;
import net.minecraft.gizmos.Gizmos;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.Vec3;

/** Fabric backend that renders immutable scenes through Minecraft's native 3D gizmo pipeline. */
public final class FabricWorldSceneRenderer {
    private final Supplier<WorldScene> sceneSupplier;

    public FabricWorldSceneRenderer(Supplier<WorldScene> sceneSupplier) {
        this.sceneSupplier = Objects.requireNonNull(sceneSupplier, "sceneSupplier");
    }

    /** Registers one extraction callback; the supplied scene may change between frames. */
    public void install() {
        WorldRenderEvents.END_EXTRACTION.register(context -> {
            WorldScene scene = sceneSupplier.get();
            if (scene == null || scene.primitives().isEmpty()) {
                return;
            }
            Gizmos.TemporaryCollection collection = context.worldRenderer().collectPerFrameGizmos();
            try {
                for (WorldPrimitive primitive : scene.primitives()) {
                    render(primitive);
                }
            } finally {
                collection.close();
            }
        });
    }

    private static void render(WorldPrimitive primitive) {
        switch (primitive) {
            case WorldLine line ->
                applyDepth(
                        Gizmos.line(toVec3(line.start()), toVec3(line.end()), line.color(), line.width()),
                        line.depth());
            case WorldArrow arrow ->
                applyDepth(
                        Gizmos.arrow(toVec3(arrow.start()), toVec3(arrow.end()), arrow.color(), arrow.width()),
                        arrow.depth());
            case WorldBox box ->
                applyDepth(
                        Gizmos.cuboid(
                                new AABB(toVec3(box.minimum()), toVec3(box.maximum())),
                                GizmoStyle.stroke(box.color(), box.width())),
                        box.depth());
            case WorldMarker marker -> {
                applyDepth(Gizmos.point(toVec3(marker.position()), marker.color(), marker.width()), marker.depth());
                applyDepth(
                        Gizmos.circle(
                                toVec3(marker.position()),
                                marker.radius(),
                                GizmoStyle.stroke(marker.color(), marker.width())),
                        marker.depth());
            }
            case WorldPolyline polyline -> {
                for (int index = 1; index < polyline.points().size(); ++index) {
                    applyDepth(
                            Gizmos.line(
                                    toVec3(polyline.points().get(index - 1)),
                                    toVec3(polyline.points().get(index)),
                                    polyline.color(),
                                    polyline.width()),
                            polyline.depth());
                }
            }
            case WorldTriangle triangle -> {
                renderTriangleEdge(triangle.a(), triangle.b(), triangle);
                renderTriangleEdge(triangle.b(), triangle.c(), triangle);
                renderTriangleEdge(triangle.c(), triangle.a(), triangle);
            }
        }
    }

    private static void renderTriangleEdge(WorldVector start, WorldVector end, WorldTriangle triangle) {
        applyDepth(Gizmos.line(toVec3(start), toVec3(end), triangle.color(), triangle.width()), triangle.depth());
    }

    private static void applyDepth(GizmoProperties properties, WorldRenderDepth depth) {
        if (depth == WorldRenderDepth.ALWAYS_ON_TOP) {
            properties.setAlwaysOnTop();
        }
    }

    private static Vec3 toVec3(WorldVector point) {
        return new Vec3(point.x(), point.y(), point.z());
    }
}
