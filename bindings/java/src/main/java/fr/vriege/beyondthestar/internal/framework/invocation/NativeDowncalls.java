package fr.vriege.beyondthestar.internal.framework.invocation;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemoryLayout;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SymbolLookup;
import java.lang.invoke.MethodHandle;

/** FFM binding and invocation mechanics, independent of feature status policy. */
public final class NativeDowncalls {
    private NativeDowncalls() {}

    @SuppressWarnings("restricted")
    public static MethodHandle bind(Linker linker, SymbolLookup symbols, String name, FunctionDescriptor descriptor) {
        MemorySegment symbol =
                symbols.find(name).orElseThrow(() -> new UnsatisfiedLinkError("missing native symbol: " + name));
        return linker.downcallHandle(symbol, descriptor);
    }

    @SuppressWarnings("restricted")
    public static MethodHandle bind(Linker linker, MemorySegment dispatch, long offset, FunctionDescriptor descriptor) {
        MemorySegment function = dispatch.get(ADDRESS, offset);
        if (function.address() == 0L) {
            throw new UnsatisfiedLinkError("native ABI dispatch function is missing at offset " + offset);
        }
        return linker.downcallHandle(function, descriptor);
    }

    public static FunctionDescriptor ofInt(MemoryLayout... arguments) {
        return FunctionDescriptor.of(JAVA_INT, arguments);
    }

    public static FunctionDescriptor ofLong(MemoryLayout... arguments) {
        return FunctionDescriptor.of(JAVA_LONG, arguments);
    }

    public static FunctionDescriptor ofVoid(MemoryLayout... arguments) {
        return FunctionDescriptor.ofVoid(arguments);
    }

    public static int intCall(MethodHandle method, Object... arguments) {
        return (int) invoke(method, arguments);
    }

    public static long longCall(MethodHandle method, Object... arguments) {
        return (long) invoke(method, arguments);
    }

    public static void voidCall(MethodHandle method, Object... arguments) {
        invoke(method, arguments);
    }

    private static Object invoke(MethodHandle method, Object... arguments) {
        try {
            return method.invokeWithArguments(arguments);
        } catch (Throwable throwable) {
            if (throwable instanceof Error error) {
                throw error;
            }
            if (throwable instanceof RuntimeException exception) {
                throw exception;
            }
            throw new IllegalStateException("native invocation failed", throwable);
        }
    }
}
