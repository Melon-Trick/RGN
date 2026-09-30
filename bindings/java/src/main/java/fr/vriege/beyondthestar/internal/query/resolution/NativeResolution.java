package fr.vriege.beyondthestar.internal.query.resolution;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.world.NativeVolumeCodec;
import fr.vriege.beyondthestar.navigation.world.ResolutionConfig;
import fr.vriege.beyondthestar.navigation.world.ResolutionRegion;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.charset.StandardCharsets;
import java.util.List;

/** Value transport for the native resolution runtime. */
public final class NativeResolution {
    private NativeResolution() {}

    public static MemorySegment settings(Arena arena, ResolutionConfig value) {
        var data = NativeStructures.structure(arena, NativeAbi.ResolutionSettings.SIZE);
        data.set(JAVA_LONG, NativeAbi.ResolutionSettings.MAXIMUM_REGIONS, value.maximumRegions());
        data.set(JAVA_FLOAT, NativeAbi.ResolutionSettings.MAXIMUM_CONNECTION_GAP, value.maximumConnectionGap());
        data.set(JAVA_INT, NativeAbi.ResolutionSettings.REJECT_OVERLAPS, value.rejectOverlaps() ? 1 : 0);
        return data;
    }

    public static MemorySegment regions(Arena arena, List<ResolutionRegion> values) {
        if (values.isEmpty()) return MemorySegment.NULL;
        var data = arena.allocate(Math.multiplyExact((long) values.size(), NativeAbi.ResolutionRegion.SIZE), 8);
        for (int i = 0; i < values.size(); i++) {
            var value = values.get(i);
            var region = data.asSlice((long) i * NativeAbi.ResolutionRegion.SIZE, NativeAbi.ResolutionRegion.SIZE);
            NativeStructures.initializeHeader(region, NativeAbi.ResolutionRegion.SIZE);
            var volume = region.asSlice(NativeAbi.ResolutionRegion.VOLUME, NativeAbi.Size.VOLUME_CONFIG);
            NativeStructures.initializeHeader(volume, NativeAbi.Size.VOLUME_CONFIG);
            NativeVolumeCodec.writeVolumeConfig(volume, value.volume());
            byte[] text = value.name().getBytes(StandardCharsets.UTF_8);
            region.set(ADDRESS, NativeAbi.ResolutionRegion.NAME, arena.allocateFrom(JAVA_BYTE, text));
            region.set(JAVA_LONG, NativeAbi.ResolutionRegion.NAME_LENGTH, text.length);
        }
        return data;
    }

    public static ResolutionRegion region(NativeFunctions runtime, MemorySegment owner, long index) {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.ResolutionRegion.SIZE);
            var name = NativeHandles.name(owner, (handle, buffer, capacity, count) -> {
                runtime.resolution().resolutionRegion(handle, index, data, buffer, capacity);
                count.set(JAVA_LONG, 0, data.get(JAVA_LONG, NativeAbi.ResolutionRegion.NAME_LENGTH));
            });
            return new ResolutionRegion(
                    name, NativeVolumeCodec.readVolumeConfig(data, NativeAbi.ResolutionRegion.VOLUME));
        }
    }
}
