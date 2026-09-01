package fr.vriege.beyondthestar.platform.minecraft.presentation.world;

/** Immutable primitive supported by the any-angle world renderer. */
public sealed interface WorldPrimitive
        permits WorldArrow, WorldBox, WorldLine, WorldMarker, WorldMovingMarker, WorldPolyline, WorldTriangle {
    WorldRenderDepth depth();
}
