package fr.vriege.beyondthestar.platform.minecraft.fabric.render.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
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
import net.fabricmc.fabric.api.client.rendering.v1.level.LevelRenderEvents;
import net.minecraft.gizmos.Gizmo;
import net.minecraft.gizmos.GizmoPrimitives;
import net.minecraft.gizmos.GizmoProperties;
import net.minecraft.gizmos.GizmoStyle;
import net.minecraft.gizmos.Gizmos;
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
        LevelRenderEvents.END_EXTRACTION.register(context -> {
            WorldScene scene = sceneSupplier.get();
            if (scene == null || scene.primitives().isEmpty()) {
                return;
            }
            if (scene != sourceScene) {
                compiledScene = CompiledScene.compile(scene, compiledScene);
                sourceScene = scene;
            }
            float tickDelta = context.deltaTracker().getGameTimeDeltaPartialTick(false);
            Gizmos.TemporaryCollection collection = context.levelRenderer().collectPerFrameGizmos();
            try {
                compiledScene.renderStaticGeometry();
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
            case WorldBox ignored -> throw new IllegalStateException("box must be rendered by a compiled batch");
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
            List<WorldPrimitive> staticSources,
            BatchedSceneGizmo depthTestedGeometry,
            BatchedSceneGizmo alwaysOnTopGeometry,
            List<WorldPrimitive> individualPrimitives) {
        private static CompiledScene empty() {
            return new CompiledScene(List.of(), BatchedSceneGizmo.empty(), BatchedSceneGizmo.empty(), List.of());
        }

        private static CompiledScene compile(WorldScene scene, CompiledScene previous) {
            List<WorldPrimitive> staticSources = new ArrayList<>();
            List<WorldPrimitive> individualPrimitives = new ArrayList<>();
            for (WorldPrimitive primitive : scene.primitives()) {
                if (primitive instanceof WorldLine
                        || primitive instanceof WorldPolyline
                        || primitive instanceof WorldTriangle
                        || primitive instanceof WorldBox) {
                    staticSources.add(primitive);
                } else {
                    individualPrimitives.add(primitive);
                }
            }
            if (staticSources.equals(previous.staticSources())) {
                return new CompiledScene(
                        previous.staticSources(),
                        previous.depthTestedGeometry(),
                        previous.alwaysOnTopGeometry(),
                        List.copyOf(individualPrimitives));
            }

            SceneBatchBuilder depthTested = new SceneBatchBuilder();
            SceneBatchBuilder alwaysOnTop = new SceneBatchBuilder();
            for (WorldPrimitive primitive : staticSources) {
                SceneBatchBuilder destination =
                        primitive.depth() == WorldRenderDepth.ALWAYS_ON_TOP ? alwaysOnTop : depthTested;
                destination.append(primitive);
            }
            return new CompiledScene(
                    List.copyOf(staticSources),
                    depthTested.build(),
                    alwaysOnTop.build(),
                    List.copyOf(individualPrimitives));
        }

        private void renderStaticGeometry() {
            if (!depthTestedGeometry.isEmpty()) {
                Gizmos.addGizmo(depthTestedGeometry);
            }
            if (!alwaysOnTopGeometry.isEmpty()) {
                Gizmos.addGizmo(alwaysOnTopGeometry).setAlwaysOnTop();
            }
        }
    }

    private static final class SceneBatchBuilder {
        private final Set<LineSegment> lines = new LinkedHashSet<>();
        private final List<TriangleFace> triangles = new ArrayList<>();
        private final List<BoxVolume> boxes = new ArrayList<>();

        private void append(WorldPrimitive primitive) {
            switch (primitive) {
                case WorldLine line -> lines.add(LineSegment.of(line.start(), line.end(), line.color(), line.width()));
                case WorldPolyline polyline -> appendPolyline(polyline);
                case WorldTriangle triangle -> appendTriangle(triangle);
                case WorldBox box -> boxes.add(BoxVolume.of(box));
                default -> throw new IllegalArgumentException("primitive cannot be compiled: " + primitive);
            }
        }

        private void appendPolyline(WorldPolyline polyline) {
            for (int index = 1; index < polyline.points().size(); ++index) {
                lines.add(LineSegment.of(
                        polyline.points().get(index - 1),
                        polyline.points().get(index),
                        polyline.color(),
                        polyline.width()));
            }
        }

        private void appendTriangle(WorldTriangle triangle) {
            lines.add(LineSegment.of(triangle.a(), triangle.b(), triangle.color(), triangle.width()));
            lines.add(LineSegment.of(triangle.b(), triangle.c(), triangle.color(), triangle.width()));
            lines.add(LineSegment.of(triangle.c(), triangle.a(), triangle.color(), triangle.width()));
            triangles.add(new TriangleFace(
                    toVec3(triangle.a()), toVec3(triangle.b()), toVec3(triangle.c()), triangle.fillColor()));
        }

        private BatchedSceneGizmo build() {
            return new BatchedSceneGizmo(List.copyOf(lines), List.copyOf(triangles), List.copyOf(boxes));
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

    private record TriangleFace(Vec3 a, Vec3 b, Vec3 c, int color) {}

    private record BoxVolume(Vec3 minimum, Vec3 maximum, int strokeColor, int fillColor, float width) {
        private static BoxVolume of(WorldBox box) {
            return new BoxVolume(
                    toVec3(box.minimum()), toVec3(box.maximum()), box.color(), box.fillColor(), box.width());
        }

        private void emit(GizmoPrimitives primitives) {
            Vec3 p000 = new Vec3(minimum.x(), minimum.y(), minimum.z());
            Vec3 p001 = new Vec3(minimum.x(), minimum.y(), maximum.z());
            Vec3 p010 = new Vec3(minimum.x(), maximum.y(), minimum.z());
            Vec3 p011 = new Vec3(minimum.x(), maximum.y(), maximum.z());
            Vec3 p100 = new Vec3(maximum.x(), minimum.y(), minimum.z());
            Vec3 p101 = new Vec3(maximum.x(), minimum.y(), maximum.z());
            Vec3 p110 = new Vec3(maximum.x(), maximum.y(), minimum.z());
            Vec3 p111 = new Vec3(maximum.x(), maximum.y(), maximum.z());

            primitives.addQuad(p000, p001, p101, p100, fillColor);
            primitives.addQuad(p010, p110, p111, p011, fillColor);
            primitives.addQuad(p000, p100, p110, p010, fillColor);
            primitives.addQuad(p001, p011, p111, p101, fillColor);
            primitives.addQuad(p000, p010, p011, p001, fillColor);
            primitives.addQuad(p100, p101, p111, p110, fillColor);

            addEdge(primitives, p000, p001);
            addEdge(primitives, p001, p101);
            addEdge(primitives, p101, p100);
            addEdge(primitives, p100, p000);
            addEdge(primitives, p010, p011);
            addEdge(primitives, p011, p111);
            addEdge(primitives, p111, p110);
            addEdge(primitives, p110, p010);
            addEdge(primitives, p000, p010);
            addEdge(primitives, p001, p011);
            addEdge(primitives, p100, p110);
            addEdge(primitives, p101, p111);
        }

        private void addEdge(GizmoPrimitives primitives, Vec3 start, Vec3 end) {
            primitives.addLine(start, end, strokeColor, width);
        }
    }

    private record BatchedSceneGizmo(List<LineSegment> lines, List<TriangleFace> triangles, List<BoxVolume> boxes)
            implements Gizmo {
        private static BatchedSceneGizmo empty() {
            return new BatchedSceneGizmo(List.of(), List.of(), List.of());
        }

        private boolean isEmpty() {
            return lines.isEmpty() && triangles.isEmpty() && boxes.isEmpty();
        }

        @Override
        public void emit(GizmoPrimitives primitives, float alpha) {
            for (BoxVolume box : boxes) {
                box.emit(primitives);
            }
            for (TriangleFace triangle : triangles) {
                primitives.addTriangleFan(new Vec3[] {triangle.a(), triangle.b(), triangle.c()}, triangle.color());
            }
            for (LineSegment line : lines) {
                primitives.addLine(line.start(), line.end(), line.color(), line.width());
            }
        }
    }
}
