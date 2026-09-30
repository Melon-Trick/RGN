package fr.vriege.beyondthestar.internal.motion.action;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.trajectory.ActionTrajectory;
import java.lang.foreign.Arena;

/** Native curve ownership and transport; all motion evaluation stays native. */
public final class NativeActionTrajectories {
    private NativeActionTrajectories() {}

    public static ActionTrajectory create(
            NativeFunctions functions, Vec3 from, Vec3 to, NavigationLinkConstraint c, int maximumGuidePoints) {
        if (maximumGuidePoints < 0 || c.guidePoints().size() > maximumGuidePoints)
            throw new IllegalArgumentException("action guide budget exceeded");
        try (var arena = Arena.ofConfined()) {
            var input = NativeActionCodec.writeEnvelope(arena, from, to, c);
            var points =
                    arena.allocate(Math.multiplyExact((long) c.guidePoints().size(), NativeAbi.Size.VEC3), Float.BYTES);
            for (int i = 0; i < c.guidePoints().size(); ++i)
                NativeGeometry.writeVec3(
                        points, (long) i * NativeAbi.Size.VEC3, c.guidePoints().get(i));
            var handle = arena.allocate(ADDRESS);
            var duration = arena.allocate(JAVA_FLOAT);
            functions.actions().actionTrajectoryCreate(input, points, maximumGuidePoints, handle, duration);
            final float seconds = duration.get(JAVA_FLOAT, 0);
            return NativeHandles.adopt(
                    handle.get(ADDRESS, 0),
                    value -> new ActionTrajectory(functions, value, seconds),
                    functions.actions()::actionTrajectoryDestroy);
        }
    }
}
