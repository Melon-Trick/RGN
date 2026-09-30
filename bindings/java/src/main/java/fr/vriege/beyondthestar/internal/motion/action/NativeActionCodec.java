package fr.vriege.beyondthestar.internal.motion.action;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanAction;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanProviderLink;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/** Shared action envelope codec for prepared plans and active immutable requests. No host policy. */
public final class NativeActionCodec {
    private NativeActionCodec() {}

    public static MemorySegment writeEnvelope(Arena arena, Vec3 from, Vec3 to, NavigationLinkConstraint c) {
        var value = NativeStructures.structure(arena, NativeAbi.Size.MOTION_PLAN_ACTION_INFO);
        value.set(JAVA_INT, NativeAbi.MotionPlanActionInfo.MOTION, c.motion().ordinal());
        NativeGeometry.writeVec3(value, NativeAbi.MotionPlanActionInfo.TAKEOFF, from);
        NativeGeometry.writeVec3(value, NativeAbi.MotionPlanActionInfo.LANDING, to);
        NativeGeometry.writeVec3(value, NativeAbi.MotionPlanActionInfo.ENTRY_DIRECTION, c.entryDirection());
        NativeGeometry.writeVec3(value, NativeAbi.MotionPlanActionInfo.EXIT_DIRECTION, c.exitDirection());
        value.set(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.DIRECTION_TOLERANCE, c.directionToleranceRadians());
        value.set(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.MINIMUM_SPEED, c.minimumSpeed());
        value.set(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.MAXIMUM_SPEED, c.maximumSpeed());
        value.set(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.DURATION, c.durationSeconds());
        NativeGeometry.writeVec3(value, NativeAbi.MotionPlanActionInfo.GRAVITY, c.gravity());
        value.set(
                JAVA_LONG,
                NativeAbi.MotionPlanActionInfo.GUIDE_POINT_COUNT,
                c.guidePoints().size());
        return value;
    }

    public static MemorySegment writePolicy(Arena arena, NavigationActionPolicy policy) {
        MemorySegment output = NativeStructures.structure(arena, NativeAbi.Size.ACTION_POLICY);
        output.set(JAVA_LONG, NativeAbi.ActionPolicy.CAPACITY, policy.capacity());
        output.set(JAVA_FLOAT, NativeAbi.ActionPolicy.TIMEOUT_SECONDS, policy.timeoutSeconds());
        output.set(JAVA_INT, NativeAbi.ActionPolicy.REQUIRE_LANDING_SUPPORT, policy.requireLandingSupport() ? 1 : 0);
        return output;
    }

    public static Optional<PendingNavigationAction> capture(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment agent,
            NavigationEngineAgent owner,
            Arena arena) {
        MemorySegment action = functions.engineActions().engineCapturePendingAction(engine, agent, arena);
        return readCapture(
                functions,
                action,
                arena,
                (execution, request, segment, elapsed, timeout, traversal, support, braking) ->
                        new PendingNavigationAction(
                                owner, execution, request, segment, elapsed, timeout, traversal, support, braking));
    }

    @FunctionalInterface
    public interface ActionFactory<T> {
        T create(
                long execution,
                long request,
                long segment,
                float elapsed,
                float timeout,
                MotionPlanAction traversal,
                boolean support,
                boolean braking);
    }

    public static <T> Optional<T> readCapture(
            NativeFunctions functions, MemorySegment action, Arena arena, ActionFactory<T> factory) {
        if (action.equals(MemorySegment.NULL)) return Optional.empty();
        try {
            return readBorrowedCapture(functions, action, arena, factory);
        } finally {
            functions.actions().actionDestroy(action);
        }
    }

    /** Reads callback-local storage without destroying its borrowed native handle. */
    public static <T> Optional<T> readBorrowedCapture(
            NativeFunctions functions, MemorySegment action, Arena arena, ActionFactory<T> factory) {
        if (action.equals(MemorySegment.NULL)) return Optional.empty();
        MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.ACTION_INFO);
        MemorySegment traversal = NativeStructures.structure(arena, NativeAbi.Size.MOTION_PLAN_ACTION_INFO);
        functions.actions().actionInfo(action, info, traversal);
        int count = Math.toIntExact(traversal.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.GUIDE_POINT_COUNT));
        MemorySegment points = arena.allocate(Math.multiplyExact((long) count, NativeAbi.Size.VEC3), Float.BYTES);
        functions.actions().actionCopyGuidePoints(action, 0, count, points);
        List<Vec3> guide = new ArrayList<>(count);
        for (int i = 0; i < count; ++i) guide.add(NativeGeometry.readVec3(points, (long) i * NativeAbi.Size.VEC3));
        return Optional.of(factory.create(
                info.get(JAVA_LONG, NativeAbi.ActionInfo.EXECUTION_ID),
                info.get(JAVA_LONG, NativeAbi.ActionInfo.REQUEST_ID),
                info.get(JAVA_LONG, NativeAbi.ActionInfo.SEGMENT_INDEX),
                info.get(JAVA_FLOAT, NativeAbi.ActionInfo.ELAPSED_SECONDS),
                info.get(JAVA_FLOAT, NativeAbi.ActionInfo.TIMEOUT_SECONDS),
                readAction(traversal, guide),
                info.get(JAVA_INT, NativeAbi.ActionInfo.REQUIRE_LANDING_SUPPORT) != 0,
                info.get(JAVA_INT, NativeAbi.ActionInfo.BRAKING_REQUESTED) != 0));
    }

    public static MotionPlanAction readAction(MemorySegment info, List<Vec3> guide) {
        NavigationTransitionMotion motion =
                switch (info.get(JAVA_INT, NativeAbi.MotionPlanActionInfo.MOTION)) {
                    case 0 -> NavigationTransitionMotion.UNCONSTRAINED;
                    case 1 -> NavigationTransitionMotion.BALLISTIC;
                    case 2 -> NavigationTransitionMotion.GUIDED;
                    default -> throw new IllegalStateException("unsupported native transition motion");
                };
        NavigationLinkConstraint constraint = new NavigationLinkConstraint(
                motion,
                NativeGeometry.readVec3(info, NativeAbi.MotionPlanActionInfo.ENTRY_DIRECTION),
                NativeGeometry.readVec3(info, NativeAbi.MotionPlanActionInfo.EXIT_DIRECTION),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.DIRECTION_TOLERANCE),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.MINIMUM_SPEED),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.MAXIMUM_SPEED),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.DURATION),
                NativeGeometry.readVec3(info, NativeAbi.MotionPlanActionInfo.GRAVITY),
                guide);
        return new MotionPlanAction(
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.TRANSITION),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.FROM_PROVIDER),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.TO_PROVIDER),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.ACTION),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.USER_DATA),
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PATH_POINT_INDEX),
                info.get(JAVA_FLOAT, NativeAbi.MotionPlanActionInfo.TRAVERSAL_COST),
                NativeGeometry.readVec3(info, NativeAbi.MotionPlanActionInfo.TAKEOFF),
                NativeGeometry.readVec3(info, NativeAbi.MotionPlanActionInfo.LANDING),
                constraint,
                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_SOURCE) == 0
                        ? Optional.empty()
                        : Optional.of(new MotionPlanProviderLink(
                                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_DOMAIN),
                                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_SOURCE),
                                info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.PROVIDER_REFERENCE))));
    }
}
