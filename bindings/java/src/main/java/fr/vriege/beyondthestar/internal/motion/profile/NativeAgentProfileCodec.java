package fr.vriege.beyondthestar.internal.motion.profile;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Internal ABI codec owned by profile. */
public final class NativeAgentProfileCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeAgentProfileCodec() {}

    public static void writeAgentProfile(Arena arena, MemorySegment target, AgentProfile profile) {
        writeLongArray(
                arena, target, NativeAbi.AgentProfile.DOMAINS, NativeAbi.AgentProfile.DOMAIN_COUNT, profile.domains());
        writeLongArray(
                arena, target, NativeAbi.AgentProfile.ACTIONS, NativeAbi.AgentProfile.ACTION_COUNT, profile.actions());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.RADIUS, profile.radius());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.HEIGHT, profile.height());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_SPEED, profile.maximumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_ACCELERATION, profile.maximumAcceleration());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_DECELERATION, profile.maximumDeceleration());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_JERK, profile.maximumJerk());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_TURN_RATE, profile.maximumTurnRateRadians());
        target.set(JAVA_INT, NativeAbi.AgentProfile.MOVE_ONLY_FORWARD, profile.moveOnlyInFacingDirection() ? 1 : 0);
    }

    private static void writeLongArray(
            Arena arena, MemorySegment target, long addressOffset, long countOffset, List<Long> values) {
        if (values.isEmpty()) {
            target.set(ADDRESS, addressOffset, MemorySegment.NULL);
            target.set(JAVA_LONG, countOffset, 0L);
            return;
        }
        MemorySegment array = arena.allocate(JAVA_LONG, values.size());
        for (int index = 0; index < values.size(); index++) {
            array.setAtIndex(JAVA_LONG, index, values.get(index));
        }
        target.set(ADDRESS, addressOffset, array);
        target.set(JAVA_LONG, countOffset, values.size());
    }
}
