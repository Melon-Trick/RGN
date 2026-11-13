// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh.Corner;
import rgn.geometry.ground.GroundMesh.Polygon;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.State;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.Revision;

/** Typed callback dispatch over the existing native QueryScope, no algorithm or roots table. */
public final class NativeGroundCallbacks extends NativeCallback {
    private NativeGroundCallbacks() {}
    private static Revision revision(GroundSampling callback) {
        return Objects.requireNonNull(callback.revision());
    }
    private static Availability sample(GroundSampling callback, GroundSampling.Mesh mesh,
                                       long polygon, Vec3 local, long token) {
        try (var context = NativeQueryContext.open(token)) {
            GroundSampling.Sink sink =
                state -> offer(context.token(), Objects.requireNonNull(state));
            return Objects.requireNonNull(
                callback.sample(new MeshView(mesh, context), polygon, local, sink, context));
        }
    }
    private static final class MeshView implements GroundSampling.View {
        private final GroundSampling.Mesh metadata;
        private final NativeQueryContext context;
        MeshView(GroundSampling.Mesh metadata, NativeQueryContext context) {
            this.metadata = metadata;
            this.context = context;
        }
        @Override
        public GroundSampling.Mesh inspect() {
            context.token();
            return metadata;
        }
        @Override
        public GroundSampling.Lookup<Vec3> vertex(long index) {
            return vertexValue(context.token(), index);
        }
        @Override
        public GroundSampling.Lookup<Polygon> polygon(long index) {
            return polygonValue(context.token(), index);
        }
        @Override
        public GroundSampling.Lookup<Corner> corner(long index) {
            return cornerValue(context.token(), index);
        }
    }
    private static native GroundSampling.Lookup<Vec3> vertexValue(long token, long index);
    private static native GroundSampling.Lookup<Polygon> polygonValue(long token, long index);
    private static native GroundSampling.Lookup<Corner> cornerValue(long token, long index);
    private static native boolean offer(long token, State state);
}
