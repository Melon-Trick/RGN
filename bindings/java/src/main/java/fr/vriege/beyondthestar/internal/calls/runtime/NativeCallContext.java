package fr.vriege.beyondthestar.internal.calls.runtime;

import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.bind;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.intCall;
import static fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls.ofInt;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import fr.vriege.beyondthestar.runtime.NativeVersion;
import java.lang.foreign.Arena;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SymbolLookup;
import java.lang.invoke.MethodHandle;
import java.nio.file.Path;
import java.util.EnumSet;

/** Negotiated ABI context and shared status/handle protocol for feature adapters. */
public final class NativeCallContext {
    private static final int REQUIRED_ABI_MAJOR = 1;
    private static final int REQUIRED_ABI_MINOR = 120;
    private final Path library;
    private final Linker linker;
    private final MemorySegment dispatch;
    private final MethodHandle apiVersion;
    private final MethodHandle getVersion;
    private final MethodHandle getLastError;

    public NativeCallContext(Path library) {
        this.library = library;
        linker = Linker.nativeLinker();
        SymbolLookup symbols = SymbolLookup.loaderLookup();

        MethodHandle getApi = bind(linker, symbols, "bts_native_get_api", ofInt(JAVA_INT, ADDRESS));
        dispatch = NativeStructures.structure(Arena.global(), NativeAbi.Size.NATIVE_API);
        int dispatchStatus = intCall(getApi, REQUIRED_ABI_MAJOR, dispatch);
        if (dispatchStatus != NativeStatus.SUCCESS.nativeValue()) {
            throw new IllegalStateException("native library rejected ABI major " + REQUIRED_ABI_MAJOR + " with status "
                    + NativeStatus.fromNative(dispatchStatus));
        }
        if (dispatch.get(JAVA_INT, NativeAbi.Api.ABI_MAJOR) != REQUIRED_ABI_MAJOR
                || dispatch.get(JAVA_INT, NativeAbi.Api.ABI_MINOR) < REQUIRED_ABI_MINOR) {
            throw new IllegalStateException("native dispatch table is older than required ABI " + REQUIRED_ABI_MAJOR
                    + "." + REQUIRED_ABI_MINOR);
        }

        apiVersion = bind(linker, dispatch, NativeAbi.Api.API_VERSION, ofInt());
        getVersion = bind(linker, dispatch, NativeAbi.Api.GET_VERSION, ofInt(ADDRESS));
        getLastError = bind(linker, dispatch, NativeAbi.Api.GET_LAST_ERROR, ofInt(ADDRESS));
    }

    public void verifyVersion() {
        NativeVersion loadedVersion = version();
        if (loadedVersion.abiMajor() != REQUIRED_ABI_MAJOR || loadedVersion.abiMinor() < REQUIRED_ABI_MINOR) {
            throw new IllegalStateException("native ABI " + loadedVersion.abiMajor() + "." + loadedVersion.abiMinor()
                    + " is incompatible with Java binding " + REQUIRED_ABI_MAJOR + "."
                    + REQUIRED_ABI_MINOR);
        }
    }

    public NativeVersion version() {
        int major = intCall(apiVersion);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.VERSION_INFO);
            check(intCall(getVersion, info));
            if (major != info.get(JAVA_INT, NativeAbi.VersionInfo.API_MAJOR)) {
                throw new IllegalStateException("native ABI bootstrap and version structure disagree");
            }
            long capabilityBits = info.get(JAVA_LONG, NativeAbi.VersionInfo.CAPABILITIES);
            EnumSet<NativeVersion.Capability> capabilities = EnumSet.noneOf(NativeVersion.Capability.class);
            for (NativeVersion.Capability capability : NativeVersion.Capability.values()) {
                if ((capabilityBits & capabilityMask(capability)) != 0L) {
                    capabilities.add(capability);
                }
            }
            return new NativeVersion(
                    info.get(JAVA_INT, NativeAbi.VersionInfo.API_MAJOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.API_MINOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.API_PATCH),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.PRODUCT_MAJOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.PRODUCT_MINOR),
                    info.get(JAVA_INT, NativeAbi.VersionInfo.PRODUCT_PATCH),
                    capabilities);
        }
    }

    public Path library() {
        return library;
    }

    public void check(int statusValue) {
        if (statusValue == NativeStatus.SUCCESS.nativeValue()) {
            return;
        }
        NativeStatus status = NativeStatus.fromNative(statusValue);
        String message = "native call failed with " + status;
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment error = NativeStructures.structure(arena, NativeAbi.Size.ERROR_INFO);
            if (intCall(getLastError, error) == NativeStatus.SUCCESS.nativeValue()) {
                String nativeMessage = error.asSlice(NativeAbi.ErrorInfo.MESSAGE, NativeAbi.ErrorInfo.MESSAGE_SIZE)
                        .getString(0);
                if (!nativeMessage.isBlank()) {
                    message = nativeMessage;
                }
            }
        }
        throw new NativeException(status, message);
    }

    public long invokerId(MethodHandle method, MemorySegment stream, MemorySegment invoker, Arena arena) {
        var output = arena.allocate(JAVA_LONG);
        check(intCall(method, stream, invoker, output));
        return output.get(JAVA_LONG, 0);
    }

    public MemorySegment outputHandle(MethodHandle method, String kind, Arena arena, Object... arguments) {
        MemorySegment output = arena.allocate(ADDRESS);
        Object[] callArguments = new Object[arguments.length + 1];
        System.arraycopy(arguments, 0, callArguments, 0, arguments.length);
        callArguments[arguments.length] = output;
        check(intCall(method, callArguments));
        return requireHandle(output.get(ADDRESS, 0), kind);
    }

    public static MemorySegment requireHandle(MemorySegment handle, String kind) {
        if (handle.address() == 0L) {
            throw new IllegalStateException("native call returned a null " + kind + " handle");
        }
        return handle;
    }

    private static long capabilityMask(NativeVersion.Capability capability) {
        return switch (capability) {
            case VOLUME_QUERY -> 1L << 0;
            case CLEARANCE -> 1L << 1;
            case KINEMATIC_QUERY -> 1L << 2;
            case SNAPSHOTS -> 1L << 3;
            case ASYNC_QUERIES -> 1L << 4;
            case TRAJECTORIES -> 1L << 5;
            case MOVEMENT -> 1L << 6;
            case DIAGNOSTICS -> 1L << 7;
            case VERSIONED_DISPATCH -> 1L << 8;
            case GROUND_NAVIGATION -> 1L << 9;
            case GROUND_DEBUG -> 1L << 10;
            case ENGINE -> 1L << 11;
            case GROUND_STREAMING -> 1L << 12;
            case AVOIDANCE -> 1L << 13;
        };
    }

    public Linker linker() {
        return linker;
    }

    public MemorySegment dispatch() {
        return dispatch;
    }

    public long readCount(MethodHandle getter, MemorySegment resource, Arena arena) {
        MemorySegment count = arena.allocate(JAVA_LONG);
        check(intCall(getter, resource, count));
        return count.get(JAVA_LONG, 0);
    }
}
