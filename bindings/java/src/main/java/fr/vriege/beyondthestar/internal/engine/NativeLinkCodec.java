package fr.vriege.beyondthestar.internal.engine;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.engine.NavigationLink;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Internal ABI codec owned by engine. */
public final class NativeLinkCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeLinkCodec() {}

    public static void writeNavigationLink(Arena arena, MemorySegment target, NavigationLink link) {
        NativeEngineHandleCodec.writeEngineHandle(
                target,
                NativeAbi.NavigationConnection.FROM_REGION,
                link.from().index(),
                link.from().generation());
        NativeEngineHandleCodec.writeEngineHandle(
                target,
                NativeAbi.NavigationConnection.TO_REGION,
                link.to().index(),
                link.to().generation());
        NativeGeometry.writeVec3(target, NativeAbi.NavigationConnection.ENTRY, link.entry());
        NativeGeometry.writeVec3(target, NativeAbi.NavigationConnection.EXIT, link.exit());
        target.set(JAVA_LONG, NativeAbi.NavigationConnection.ACTION, link.action());
        target.set(JAVA_LONG, NativeAbi.NavigationConnection.USER_DATA, link.userData());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.TRAVERSAL_COST, link.traversalCost());
        target.set(JAVA_INT, NativeAbi.NavigationConnection.BIDIRECTIONAL, link.bidirectional() ? 1 : 0);
        target.set(JAVA_INT, NativeAbi.NavigationConnection.ENABLED, link.enabled() ? 1 : 0);

        NavigationLinkConstraint constraint = link.constraint();
        int motion =
                switch (constraint.motion()) {
                    case UNCONSTRAINED -> 0;
                    case BALLISTIC -> 1;
                    case GUIDED -> 2;
                };
        target.set(JAVA_INT, NativeAbi.NavigationConnection.MOTION, motion);
        NativeGeometry.writeVec3(target, NativeAbi.NavigationConnection.ENTRY_DIRECTION, constraint.entryDirection());
        NativeGeometry.writeVec3(target, NativeAbi.NavigationConnection.EXIT_DIRECTION, constraint.exitDirection());
        target.set(
                JAVA_FLOAT,
                NativeAbi.NavigationConnection.DIRECTION_TOLERANCE_RADIANS,
                constraint.directionToleranceRadians());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.MINIMUM_SPEED, constraint.minimumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.MAXIMUM_SPEED, constraint.maximumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.DURATION, constraint.durationSeconds());
        NativeGeometry.writeVec3(target, NativeAbi.NavigationConnection.GRAVITY, constraint.gravity());

        List<Vec3> guidePoints = constraint.guidePoints();
        if (guidePoints.isEmpty()) {
            target.set(ADDRESS, NativeAbi.NavigationConnection.GUIDE_POINTS, MemorySegment.NULL);
        } else {
            MemorySegment nativeGuidePoints =
                    arena.allocate((long) guidePoints.size() * NativeAbi.Size.VEC3, Float.BYTES);
            for (int index = 0; index < guidePoints.size(); ++index) {
                NativeGeometry.writeVec3(nativeGuidePoints, (long) index * NativeAbi.Size.VEC3, guidePoints.get(index));
            }
            target.set(ADDRESS, NativeAbi.NavigationConnection.GUIDE_POINTS, nativeGuidePoints);
        }
        target.set(JAVA_LONG, NativeAbi.NavigationConnection.GUIDE_POINT_COUNT, guidePoints.size());
    }
}
