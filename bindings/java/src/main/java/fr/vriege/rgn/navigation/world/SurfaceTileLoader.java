package fr.vriege.rgn.navigation.world;

import fr.vriege.rgn.geometry.TriangleMesh;

/** Retained lazy geometry source; callbacks must not call back into the same runtime. */
@FunctionalInterface
public interface SurfaceTileLoader {
    /** Produces geometry copied before this invocation returns to native code.
     * @return mesh, or null to decline this load */
    TriangleMesh load();
}
