package fr.vriege.beyondthestar.platform.minecraft.fabric.render.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldArrow;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldBox;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldLine;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldMarker;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldMovingMarker;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPolyline;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPrimitive;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldTriangle;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Objects;
import java.util.Set;
import java.util.function.Supplier;
import net.fabricmc.fabric.api.client.rendering.v1.world.WorldRenderEvents;
import net.minecraft.gizmos.Gizmo;
import net.minecraft.gizmos.GizmoPrimitives;
import net.minecraft.gizmos.GizmoProperties;
import net.minecraft.gizmos.GizmoStyle;
import net.minecraft.gizmos.Gizmos;
import net.minecraft.world.phys.AABB;
import net.minecraft.world.phys.Vec3;

/** Fabric backend that renders immutable scenes through Minecraft's native 3D gizmo pipeline. */
public final class FabricWorldSceneRenderer {
    private final Supplier<WorldScene> sceneSupplier;
    private WorldScene sourceScene;
    private CompiledScene compiledScene = CompiledScene.empty();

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
            if (scene != sourceScene) {
                compiledScene = CompiledScene.compile(scene, compiledScene);
                sourceScene = scene;
            }
            float tickDelta = context.tickCounter().getGameTimeDeltaPartialTick(false);
            Gizmos.TemporaryCollection collection = context.worldRenderer().collectPerFrameGizmos();
            try {
                compiledScene.renderLines();
                for (WorldPrimitive primitive : compiledScene.individualPrimitives()) {
                    render(primitive, tickDelta);
                }
            } finally {
                collection.close();
            }
        });
    }

    private static void render(WorldPrimitive primitive, float tickDelta) {
        switch (primitive) {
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
            case WorldMovingMarker marker -> {
                Vec3 position = interpolate(marker.previousPosition(), marker.position(), tickDelta);
                applyDepth(Gizmos.point(position, marker.color(), marker.width()), marker.depth());
                applyDepth(
                        Gizmos.circle(position, marker.radius(), GizmoStyle.stroke(marker.color(), marker.width())),
                        marker.depth());
            }
            case WorldLine ignored -> throw new IllegalStateException("line must be rendered by a compiled batch");
            case WorldPolyline ignored ->
                throw new IllegalStateException("polyline must be rendered by a compiled batch");
            case WorldTriangle ignored ->
                throw new IllegalStateException("triangle must be rendered by a compiled batch");
        }
    }

    private static Vec3 interpolate(WorldVector previous, WorldVector current, float tickDelta) {
        double factor = Math.max(0.0, Math.min(1.0, tickDelta));
        return new Vec3(
                previous.x() + (current.x() - previous.x()) * factor,
                previous.y() + (current.y() - previous.y()) * factor,
                previous.z() + (current.z() - previous.z()) * factor);
    }

    private static void applyDepth(GizmoProperties properties, WorldRenderDepth depth) {
        if (depth == WorldRenderDepth.ALWAYS_ON_TOP) {
            properties.setAlwaysOnTop();
        }
    }

    private static Vec3 toVec3(WorldVector point) {
        return new Vec3(point.x(), point.y(), point.z());
    }

    private record CompiledScene(
            List<WorldPrimitive> lineSources,
            BatchedLineGizmo depthTestedLines,
            BatchedLineGizmo alwaysOnTopLines,
            List<WorldPrimitive> individualPrimitives) {
        private static CompiledScene empty() {
            return new CompiledScene(List.of(), BatchedLineGizmo.empty(), BatchedLineGizmo.empty(), List.of());
        }

        private static CompiledScene compile(WorldScene scene, CompiledScene previous) {
            List<WorldPrimitive> lineSources = new ArrayList<>();
            List<WorldPrimitive> individualPrimitives = new ArrayList<>();
            for (WorldPrimitive primitive : scene.primitives()) {
                if (primitive instanceof WorldLine
                        || primitive instanceof WorldPolyline
                        || primitive instanceof WorldTriangle) {
                    lineSources.add(primitive);
                } else {
                    individualPrimitives.add(primitive);
                }
            }
            if (lineSources.equals(previous.lineSources())) {
                return new CompiledScene(
                        previous.lineSources(),
                        previous.depthTestedLines(),
                        previous.alwaysOnTopLines(),
                        List.copyOf(individualPrimitives));
            }

            Set<LineSegment> depthTestedLines = new LinkedHashSet<>();
            Set<LineSegment> alwaysOnTopLines = new LinkedHashSet<>();
            for (WorldPrimitive primitive : lineSources) {
                Set<LineSegment> destination =
                        primitive.depth() == WorldRenderDepth.ALWAYS_ON_TOP ? alwaysOnTopLines : depthTestedLines;
                appendLines(destination, primitive);
            }
            return new CompiledScene(
                    List.copyOf(lineSources),
                    new BatchedLineGizmo(List.copyOf(depthTestedLines)),
                    new BatchedLineGizmo(List.copyOf(alwaysOnTopLines)),
                    List.copyOf(individualPrimitives));
        }

        private static void appendLines(Set<LineSegment> destination, WorldPrimitive primitive) {
            switch (primitive) {
                case WorldLine line ->
                    destination.add(LineSegment.of(line.start(), line.end(), line.color(), line.width()));
                case WorldPolyline polyline -> {
                    for (int index = 1; index < polyline.points().size(); ++index) {
                        destination.add(LineSegment.of(
                                polyline.points().get(index - 1),
                                polyline.points().get(index),
                                polyline.color(),
                                polyline.width()));
                    }
                }
                case WorldTriangle triangle -> {
                    destination.add(LineSegment.of(triangle.a(), triangle.b(), triangle.color(), triangle.width()));
                    destination.add(LineSegment.of(triangle.b(), triangle.c(), triangle.color(), triangle.width()));
                    destination.add(LineSegment.of(triangle.c(), triangle.a(), triangle.color(), triangle.width()));
                }
                default -> throw new IllegalArgumentException("primitive cannot be compiled as lines: " + primitive);
            }
        }

        private void renderLines() {
            if (!depthTestedLines.isEmpty()) {
                Gizmos.addGizmo(depthTestedLines);
            }
            if (!alwaysOnTopLines.isEmpty()) {
                Gizmos.addGizmo(alwaysOnTopLines).setAlwaysOnTop();
            }
        }
    }

    private record LineSegment(Vec3 start, Vec3 end, int color, float width) {
        private static LineSegment of(WorldVector start, WorldVector end, int color, float width) {
            return compare(start, end) <= 0
                    ? new LineSegment(toVec3(start), toVec3(end), color, width)
                    : new LineSegment(toVec3(end), toVec3(start), color, width);
        }

        private static int compare(WorldVector first, WorldVector second) {
            int x = Double.compare(first.x(), second.x());
            if (x != 0) {
                return x;
            }
            int y = Double.compare(first.y(), second.y());
            return y != 0 ? y : Double.compare(first.z(), second.z());
        }
    }

    private record BatchedLineGizmo(List<LineSegment> lines) implements Gizmo {
        private static BatchedLineGizmo empty() {
            return new BatchedLineGizmo(List.of());
        }

        private boolean isEmpty() {
            return lines.isEmpty();
        }

        @Override
        public void emit(GizmoPrimitives primitives, float alpha) {
            for (LineSegment line : lines) {
                primitives.addLine(line.start(), line.end(), line.color(), line.width());
            }
        }
    }
}
