package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.ArrayList;
import java.util.List;

/** Immutable collection of world-space primitives submitted as one debug scene. */
public record WorldScene(List<WorldPrimitive> primitives) {
    public WorldScene {
        primitives = List.copyOf(primitives);
    }

    public static Builder builder() {
        return new Builder();
    }

    /** Fluent scene assembler kept independent from host rendering callbacks. */
    public static final class Builder {
        private final List<WorldPrimitive> primitives = new ArrayList<>();

        public Builder line(WorldVector start, WorldVector end, int color, float width, WorldRenderDepth depth) {
            primitives.add(new WorldLine(start, end, color, width, depth));
            return this;
        }

        public Builder arrow(WorldVector start, WorldVector end, int color, float width, WorldRenderDepth depth) {
            primitives.add(new WorldArrow(start, end, color, width, depth));
            return this;
        }

        public Builder box(WorldVector minimum, WorldVector maximum, int color, float width, WorldRenderDepth depth) {
            primitives.add(new WorldBox(minimum, maximum, color, width, depth));
            return this;
        }

        public Builder box(
                WorldVector minimum,
                WorldVector maximum,
                int strokeColor,
                int fillColor,
                float width,
                WorldRenderDepth depth) {
            primitives.add(new WorldBox(minimum, maximum, strokeColor, fillColor, width, depth));
            return this;
        }

        public Builder marker(WorldVector position, int color, float radius, float width, WorldRenderDepth depth) {
            primitives.add(new WorldMarker(position, color, radius, width, depth));
            return this;
        }

        public Builder movingMarker(
                WorldVector previousPosition,
                WorldVector position,
                int color,
                float radius,
                float width,
                WorldRenderDepth depth) {
            primitives.add(new WorldMovingMarker(previousPosition, position, color, radius, width, depth));
            return this;
        }

        /** Adds an already validated primitive, allowing presenters to cache expensive geometry. */
        public Builder primitive(WorldPrimitive primitive) {
            primitives.add(primitive);
            return this;
        }

        public Builder polyline(List<WorldVector> points, int color, float width, WorldRenderDepth depth) {
            if (points.size() >= 2) {
                primitives.add(new WorldPolyline(points, color, width, depth));
            }
            return this;
        }

        public Builder triangle(
                WorldVector a, WorldVector b, WorldVector c, int color, float width, WorldRenderDepth depth) {
            primitives.add(new WorldTriangle(a, b, c, color, width, depth));
            return this;
        }

        public Builder triangle(
                WorldVector a,
                WorldVector b,
                WorldVector c,
                int strokeColor,
                int fillColor,
                float width,
                WorldRenderDepth depth) {
            primitives.add(new WorldTriangle(a, b, c, strokeColor, fillColor, width, depth));
            return this;
        }

        public WorldScene build() {
            return new WorldScene(primitives);
        }
    }
}
