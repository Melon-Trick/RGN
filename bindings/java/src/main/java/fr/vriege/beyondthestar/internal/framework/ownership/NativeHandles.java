package fr.vriege.beyondthestar.internal.framework.ownership;

import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.charset.StandardCharsets;
import java.util.Optional;
import java.util.function.BiFunction;
import java.util.function.Consumer;
import java.util.function.Function;

/** Common ownership transfer and counted UTF-8 handle metadata. */
public final class NativeHandles {
    private NativeHandles() {}

    public static <T> Optional<T> optionalView(
            MemorySegment pointer, Runnable guard, BiFunction<MemorySegment, Runnable, T> construct) {
        guard.run();
        return pointer.address() == 0 ? Optional.empty() : Optional.of(construct.apply(pointer, guard));
    }

    public static <T> T adopt(
            MemorySegment handle, Function<MemorySegment, T> construct, Consumer<MemorySegment> destroy) {
        try {
            return construct.apply(handle);
        } catch (RuntimeException | Error failure) {
            try {
                destroy.accept(handle);
            } catch (RuntimeException | Error cleanup) {
                failure.addSuppressed(cleanup);
            }
            throw failure;
        }
    }

    public static <T> T create(
            Function<Arena, MemorySegment> create,
            Function<MemorySegment, T> construct,
            Consumer<MemorySegment> destroy) {
        try (Arena arena = Arena.ofConfined()) {
            return adopt(create.apply(arena), construct, destroy);
        }
    }

    @FunctionalInterface
    public interface NameWriter {
        void copy(MemorySegment handle, MemorySegment output, long capacity, MemorySegment count);
    }

    public static String name(MemorySegment handle, NameWriter writer) {
        try (Arena arena = Arena.ofConfined()) {
            var count = arena.allocate(JAVA_LONG);
            writer.copy(handle, MemorySegment.NULL, 0, count);
            long size = count.get(JAVA_LONG, 0);
            var data = arena.allocate(Math.max(1, size));
            writer.copy(handle, data, size, count);
            return new String(data.asSlice(0, size).toArray(JAVA_BYTE), StandardCharsets.UTF_8);
        }
    }
}
