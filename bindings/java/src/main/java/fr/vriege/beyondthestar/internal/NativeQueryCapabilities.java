package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.query.QueryCapabilities;
import fr.vriege.beyondthestar.navigation.query.QueryFeature;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.EnumSet;
import java.util.Set;
import java.util.function.BiConsumer;

/** Shared marshalling for built-in declarations and registered provider capabilities. */
public final class NativeQueryCapabilities {
    private NativeQueryCapabilities() {}

    public static QueryCapabilities read(BiConsumer<MemorySegment, Arena> operation) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment data = NativeMemory.structure(arena, NativeAbi.QueryCapabilities.SIZE);
            operation.accept(data, arena);
            return new QueryCapabilities(
                    decode(
                            SearchAlgorithm.class,
                            Integer.toUnsignedLong(data.get(JAVA_INT, NativeAbi.QueryCapabilities.NATIVE_ALGORITHMS))),
                    decode(
                            SearchAlgorithm.class,
                            Integer.toUnsignedLong(data.get(JAVA_INT, NativeAbi.QueryCapabilities.ADAPTED_ALGORITHMS))),
                    decode(QueryFeature.class, data.get(JAVA_LONG, NativeAbi.QueryCapabilities.SUPPORTED_FEATURES)),
                    decode(QueryFeature.class, data.get(JAVA_LONG, NativeAbi.QueryCapabilities.ADAPTED_FEATURES)),
                    decode(QueryFeature.class, data.get(JAVA_LONG, NativeAbi.QueryCapabilities.UNAVAILABLE_FEATURES)));
        }
    }

    private static <E extends Enum<E>> Set<E> decode(Class<E> type, long mask) {
        EnumSet<E> result = EnumSet.noneOf(type);
        for (E entry : type.getEnumConstants()) if ((mask & (1L << entry.ordinal())) != 0) result.add(entry);
        return result;
    }
}
