package fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics;

import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationCorridorMesh;
import java.util.ArrayList;
import java.util.List;

/** Worker-side ABI transfer only: never filters, triangulates or invents native corridor cells. */
public final class SelectedCorridorMapper {
    private SelectedCorridorMapper() {}

    public static List<NavigationCorridorMesh> capture(NavigationPath path) {
        int count = Math.toIntExact(path.corridorCount());
        ArrayList<NavigationCorridorMesh> result = new ArrayList<>(count);
        for (int index = 0; index < count; ++index) {
            try (var corridor = path.corridor(index)) {
                var info = corridor.info();
                float[] vertices = corridor.vertices(0, Math.toIntExact(info.vertexCount()));
                // Native Z-up to Minecraft Y-up. Preserve heights from the detail surface.
                for (int vertex = 0; vertex < vertices.length; vertex += 3) {
                    float y = vertices[vertex + 1];
                    vertices[vertex + 1] = vertices[vertex + 2];
                    vertices[vertex + 2] = y;
                }
                long[] nativeTriangles = corridor.triangles(0, Math.toIntExact(info.triangleCount()));
                int[] triangles = new int[nativeTriangles.length];
                for (int triangle = 0; triangle < triangles.length; ++triangle) {
                    triangles[triangle] = Math.toIntExact(nativeTriangles[triangle]);
                }
                var nativeCells = corridor.cells(0, Math.toIntExact(info.cellCount()));
                int[] cells = new int[Math.multiplyExact(nativeCells.size(), 3)];
                for (int cell = 0; cell < nativeCells.size(); ++cell) {
                    var source = nativeCells.get(cell);
                    cells[cell * 3] = Math.toIntExact(source.firstVertex());
                    cells[cell * 3 + 1] = Math.toIntExact(source.boundaryVertexCount());
                    cells[cell * 3 + 2] = source.transition() ? 1 : 0;
                }
                result.add(new NavigationCorridorMesh(info.source(), vertices, triangles, cells));
            }
        }
        return List.copyOf(result);
    }
}
