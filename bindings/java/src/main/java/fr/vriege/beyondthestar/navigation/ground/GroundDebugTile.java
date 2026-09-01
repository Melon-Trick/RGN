package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.geometry.Bounds3;

/**
 * Spatial Detour tile and the contiguous polygon range it owns in a debug snapshot.
 *
 * @param bounds world-space bounds of the tile
 * @param gridX Detour horizontal tile coordinate
 * @param gridY Detour depth tile coordinate
 * @param layer Detour vertical layer
 * @param firstPolygon first polygon index in the flattened snapshot
 * @param polygonCount number of flattened polygons owned by this tile
 */
public record GroundDebugTile(Bounds3 bounds, int gridX, int gridY, int layer, long firstPolygon, long polygonCount) {}
