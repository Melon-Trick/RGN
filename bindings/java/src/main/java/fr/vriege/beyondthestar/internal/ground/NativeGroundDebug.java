package fr.vriege.beyondthestar.internal.ground;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugLink;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugPolygon;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugQueryState;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugTile;
import fr.vriege.beyondthestar.navigation.ground.GroundPathExtractionFailure;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/** Shared decoder for ground snapshots returned by direct providers and NavigationEngine. */
public final class NativeGroundDebug {
    private NativeGroundDebug() {}

    public static GroundDebugSnapshot read(NativeFunctions functions, MemorySegment snapshot, Arena arena) {
        MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.GROUND_DEBUG_INFO);
        functions.ground().groundDebugInfo(snapshot, info);
        int tileCount = collectionSize(info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.TILE_COUNT), "tile");
        int polygonCount = collectionSize(info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.POLYGON_COUNT), "polygon");
        int linkCount = collectionSize(info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.LINK_COUNT), "link");

        List<GroundDebugTile> tiles = new ArrayList<>(tileCount);
        MemorySegment tile = NativeStructures.structure(arena, NativeAbi.Size.GROUND_DEBUG_TILE);
        for (int index = 0; index < tileCount; index++) {
            functions.ground().groundDebugTile(snapshot, index, tile);
            tiles.add(new GroundDebugTile(
                    NativeGeometry.readBounds(tile, NativeAbi.GroundDebugTile.BOUNDS),
                    tile.get(JAVA_INT, NativeAbi.GroundDebugTile.GRID_X),
                    tile.get(JAVA_INT, NativeAbi.GroundDebugTile.GRID_Y),
                    tile.get(JAVA_INT, NativeAbi.GroundDebugTile.LAYER),
                    tile.get(JAVA_LONG, NativeAbi.GroundDebugTile.FIRST_POLYGON),
                    tile.get(JAVA_LONG, NativeAbi.GroundDebugTile.POLYGON_COUNT)));
        }

        List<GroundDebugPolygon> polygons = new ArrayList<>(polygonCount);
        MemorySegment polygon = NativeStructures.structure(arena, NativeAbi.Size.GROUND_DEBUG_POLYGON);
        for (int index = 0; index < polygonCount; index++) {
            functions.ground().groundDebugPolygon(snapshot, index, polygon);
            int vertexCount = polygon.get(JAVA_INT, NativeAbi.GroundDebugPolygon.VERTEX_COUNT);
            List<Vec3> vertices = new ArrayList<>(vertexCount);
            for (int vertex = 0; vertex < vertexCount; vertex++) {
                vertices.add(NativeGeometry.readVec3(
                        polygon, NativeAbi.GroundDebugPolygon.VERTICES + (long) vertex * NativeAbi.Size.VEC3));
            }
            int flags = polygon.get(JAVA_INT, NativeAbi.GroundDebugPolygon.FLAGS);
            polygons.add(new GroundDebugPolygon(
                    vertices,
                    polygon.get(JAVA_LONG, NativeAbi.GroundDebugPolygon.REFERENCE),
                    polygon.get(JAVA_INT, NativeAbi.GroundDebugPolygon.AREA),
                    (flags & 1) != 0,
                    (flags & 2) != 0,
                    (flags & 4) != 0,
                    (flags & 8) != 0,
                    (flags & 16) != 0));
        }

        List<GroundDebugLink> links = new ArrayList<>(linkCount);
        MemorySegment link = NativeStructures.structure(arena, NativeAbi.Size.GROUND_DEBUG_LINK);
        for (int index = 0; index < linkCount; index++) {
            functions.ground().groundDebugLink(snapshot, index, link);
            int flags = link.get(JAVA_INT, NativeAbi.GroundDebugLink.FLAGS);
            links.add(new GroundDebugLink(
                    NativeGeometry.readVec3(link, NativeAbi.GroundDebugLink.START),
                    NativeGeometry.readVec3(link, NativeAbi.GroundDebugLink.END),
                    link.get(JAVA_FLOAT, NativeAbi.GroundDebugLink.RADIUS),
                    Integer.toUnsignedLong(link.get(JAVA_INT, NativeAbi.GroundDebugLink.IDENTIFIER)),
                    (flags & 1) != 0,
                    (flags & 2) != 0,
                    (flags & 16) != 0,
                    (flags & 4) != 0,
                    (flags & 8) != 0));
        }

        return new GroundDebugSnapshot(
                queryState(info.get(JAVA_INT, NativeAbi.GroundDebugInfo.QUERY_STATE)),
                extractionFailure(info.get(JAVA_INT, NativeAbi.GroundDebugInfo.EXTRACTION_FAILURE)),
                NativeGeometry.readVec3(info, NativeAbi.GroundDebugInfo.QUERY_START),
                NativeGeometry.readVec3(info, NativeAbi.GroundDebugInfo.QUERY_GOAL),
                optionalVec3(
                        info, NativeAbi.GroundDebugInfo.HAS_PROJECTED_START, NativeAbi.GroundDebugInfo.PROJECTED_START),
                optionalVec3(
                        info, NativeAbi.GroundDebugInfo.HAS_PROJECTED_GOAL, NativeAbi.GroundDebugInfo.PROJECTED_GOAL),
                info.get(JAVA_LONG, NativeAbi.GroundDebugInfo.CORRIDOR_POLYGON_COUNT),
                tiles,
                polygons,
                links);
    }

    private static GroundPathExtractionFailure extractionFailure(int value) {
        GroundPathExtractionFailure[] failures = GroundPathExtractionFailure.values();
        if (value < 0 || value >= failures.length) {
            throw new IllegalStateException("unknown native ground extraction failure " + value);
        }
        return failures[value];
    }

    private static Optional<Vec3> optionalVec3(MemorySegment info, long presenceOffset, long valueOffset) {
        return info.get(JAVA_INT, presenceOffset) == 0
                ? Optional.empty()
                : Optional.of(NativeGeometry.readVec3(info, valueOffset));
    }

    private static GroundDebugQueryState queryState(int value) {
        GroundDebugQueryState[] states = GroundDebugQueryState.values();
        if (value < 0 || value >= states.length) {
            throw new IllegalStateException("unknown native ground debug query state " + value);
        }
        return states[value];
    }

    private static int collectionSize(long count, String kind) {
        if (count < 0L || count > Integer.MAX_VALUE) {
            throw new IllegalStateException("native ground debug " + kind + " count is not representable in Java");
        }
        return (int) count;
    }
}
