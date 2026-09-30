package fr.vriege.beyondthestar.internal.query.services;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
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
            MemorySegment data = NativeStructures.structure(arena, NativeAbi.QueryCapabilities.SIZE);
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

    public static void write(MemorySegment target, QueryCapabilities value) {
        target.set(JAVA_INT, 0, NativeAbi.QueryCapabilities.SIZE);
        target.set(JAVA_INT, 4, 1);
        target.set(JAVA_INT, NativeAbi.QueryCapabilities.NATIVE_ALGORITHMS, (int) mask(value.nativeAlgorithms()));
        target.set(JAVA_INT, NativeAbi.QueryCapabilities.ADAPTED_ALGORITHMS, (int) mask(value.adaptedAlgorithms()));
        target.set(JAVA_LONG, NativeAbi.QueryCapabilities.SUPPORTED_FEATURES, mask(value.supported()));
        target.set(JAVA_LONG, NativeAbi.QueryCapabilities.ADAPTED_FEATURES, mask(value.adapted()));
        target.set(JAVA_LONG, NativeAbi.QueryCapabilities.UNAVAILABLE_FEATURES, mask(value.unavailable()));
    }

    static long mask(Set<? extends Enum<?>> values) {
        long mask = 0;
        for (var value : values) mask |= 1L << value.ordinal();
        return mask;
    }

    static <E extends Enum<E>> Set<E> decode(Class<E> type, long mask) {
        EnumSet<E> result = EnumSet.noneOf(type);
        for (E entry : type.getEnumConstants()) if ((mask & (1L << entry.ordinal())) != 0) result.add(entry);
        return result;
    }
}
