package fr.vriege.beyondthestar.platform.minecraft.fabric.render.world;

/** Immutable primitive supported by the any-angle world renderer. */
public sealed interface WorldPrimitive permits WorldArrow, WorldBox, WorldLine, WorldMarker, WorldPolyline {
    WorldRenderDepth depth();
}
