package fr.vriege.beyondthestar.internal.archive;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_BYTE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.UncheckedIOException;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;
import java.util.function.BiConsumer;
import java.util.function.Function;
import java.util.function.Supplier;

/** Borrowed binary streams. The native codec owns format, checksums and allocation limits. */
public final class NativeArchiveIO {
    private NativeArchiveIO() {}

    public static void write(
            NativeResource resource,
            NativeFunctions runtime,
            OutputStream output,
            BiConsumer<MemorySegment, MemorySegment> writer)
            throws IOException {
        io(() -> resource.borrow(runtime, handle -> {
            try (var arena = Arena.ofConfined()) {
                output(output, arena, descriptor -> {
                    writer.accept(handle, descriptor);
                    return null;
                });
            }
            return null;
        }));
    }

    public static byte[] bytes(
            NativeResource resource, NativeFunctions runtime, BiConsumer<MemorySegment, MemorySegment> writer) {
        var output = new ByteArrayOutputStream();
        try {
            write(resource, runtime, output, writer);
        } catch (IOException failure) {
            throw new UncheckedIOException(failure);
        }
        return output.toByteArray();
    }

    private static final MemorySegment READ = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "read",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_LONG, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            long.class,
            MemorySegment.class);
    private static final MemorySegment WRITE = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "write",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_LONG),
            MemorySegment.class,
            MemorySegment.class,
            long.class);

    public static <T> T io(Supplier<T> operation) throws IOException {
        try {
            return operation.get();
        } catch (IllegalStateException failure) {
            if (failure.getCause() instanceof IOException io) throw io;
            throw failure;
        }
    }

    public static <T> T input(InputStream input, Arena arena, Function<MemorySegment, T> operation) {
        try (var owner = new NativeCallbackOwner(Objects.requireNonNull(input))) {
            var descriptor = NativeStructures.structure(arena, NativeAbi.ReadStream.SIZE);
            descriptor.set(ADDRESS, NativeAbi.ReadStream.USER_DATA, owner.token());
            descriptor.set(ADDRESS, NativeAbi.ReadStream.READ, READ);
            return NativeCallbackOwner.invokeChecked(() -> operation.apply(descriptor));
        }
    }

    public static MemorySegment input(byte[] bytes, Arena arena) {
        var descriptor = NativeStructures.structure(arena, NativeAbi.ReadStream.SIZE);
        descriptor.set(
                ADDRESS, NativeAbi.ReadStream.DATA, arena.allocateFrom(JAVA_BYTE, Objects.requireNonNull(bytes)));
        descriptor.set(JAVA_LONG, NativeAbi.ReadStream.DATA_SIZE, bytes.length);
        return descriptor;
    }

    public static void output(OutputStream output, Arena arena, Function<MemorySegment, Void> operation) {
        try (var owner = new NativeCallbackOwner(Objects.requireNonNull(output))) {
            var descriptor = NativeStructures.structure(arena, NativeAbi.WriteStream.SIZE);
            descriptor.set(ADDRESS, NativeAbi.WriteStream.USER_DATA, owner.token());
            descriptor.set(ADDRESS, NativeAbi.WriteStream.WRITE, WRITE);
            NativeCallbackOwner.invokeChecked(() -> operation.apply(descriptor));
        }
    }
    // Pointers are borrowed only for the synchronous native callback; sizes come from that buffer.
    @SuppressWarnings("restricted")
    private static int read(MemorySegment token, MemorySegment destination, long capacity, MemorySegment count) {
        try {
            var input = NativeCallbackOwner.callback(token, InputStream.class);
            byte[] bytes = new byte[(int) Math.min(capacity, 65536)];
            int size = input.read(bytes);
            if (size == 0 && bytes.length > 0) {
                int next = input.read();
                if (next < 0) size = -1;
                else {
                    bytes[0] = (byte) next;
                    size = 1;
                }
            }
            if (size > 0)
                destination
                        .reinterpret(size)
                        .copyFrom(MemorySegment.ofArray(bytes).asSlice(0, size));
            count.reinterpret(Long.BYTES).set(JAVA_LONG, 0, Math.max(0, size));
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }

    @SuppressWarnings("restricted")
    private static int write(MemorySegment token, MemorySegment source, long size) {
        try {
            var output = NativeCallbackOwner.callback(token, OutputStream.class);
            // Native output is capped at 64 KiB, independent of archive size.
            if (size < 0 || size > 65536) throw new IllegalArgumentException("invalid native write size");
            output.write(source.reinterpret(size).toArray(JAVA_BYTE));
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}
