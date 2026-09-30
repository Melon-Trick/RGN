package fr.vriege.beyondthestar.navigation.engine;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.MemorySegment;

/** Shared Engine/playback frame decoding. */
final class NativeEngineFrames {
    private NativeEngineFrames() {}

    public static NavigationEngineFrame read(MemorySegment value) {
        return new NavigationEngineFrame(
                value.get(JAVA_LONG, NativeAbi.EngineFrame.REQUEST_ID),
                NavigationEngineAgentState.fromNative(value.get(JAVA_INT, NativeAbi.EngineFrame.STATE)),
                NativeStatus.fromNative(value.get(JAVA_INT, NativeAbi.EngineFrame.PATH_STATUS)),
                NativeControllerCodec.readMovementCommand(value, NativeAbi.EngineFrame.MOVEMENT),
                NativeGeometry.readVec3(value, NativeAbi.EngineFrame.DESTINATION),
                value.get(JAVA_LONG, NativeAbi.EngineFrame.SEGMENT_INDEX),
                value.get(JAVA_LONG, NativeAbi.EngineFrame.SEGMENT_COUNT),
                value.get(JAVA_INT, NativeAbi.EngineFrame.HAS_TRANSITION) != 0,
                NativeControllerCodec.readMovementProgress(value, NativeAbi.EngineFrame.PROGRESS));
    }
}
