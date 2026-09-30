package fr.vriege.beyondthestar.internal.query.observer;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.query.QueryExpansionListener;
import fr.vriege.beyondthestar.navigation.query.QueryObserver;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Objects;

/** Retained bridge for the native Planning observer contract. */
public final class NativeQueryObserver {
    private NativeQueryObserver() {}

    private static final MemorySegment EXPANDED = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "expanded",
            void.class,
            FunctionDescriptor.ofVoid(ADDRESS, JAVA_LONG, NativeGeometry.INT3, JAVA_FLOAT),
            MemorySegment.class,
            long.class,
            MemorySegment.class,
            float.class);

    public static QueryObserver create(NativeFunctions functions, QueryExpansionListener listener) {
        var owner = new NativeCallbackOwner(Objects.requireNonNull(listener));
        try (Arena arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.QueryObserverSettings.SIZE);
            settings.set(ADDRESS, NativeAbi.QueryObserverSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.QueryObserverSettings.EXPANDED, EXPANDED);
            settings.set(ADDRESS, NativeAbi.QueryObserverSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.QueryObserverSettings.RELEASE, NativeCallbackOwner.RELEASE);
            var handle = functions.observer().queryObserverCreate(settings, arena);
            return NativeHandles.adopt(
                    handle,
                    value -> new QueryObserver(
                            functions,
                            value,
                            () -> owner.rethrowFailure("query observer callback failed"),
                            owner::close),
                    functions.observer()::queryObserverDestroy);
        } catch (RuntimeException | Error failure) {
            owner.close();
            throw failure;
        }
    }

    private static void expanded(MemorySegment token, long volume, MemorySegment coordinate, float cost) {
        try {
            NativeCallbackOwner.callback(token, QueryExpansionListener.class)
                    .expanded(volume, NativeGeometry.readVoxelCoordinate(coordinate, 0), cost);
        } catch (Throwable failure) {
            NativeCallbackOwner.failed(token, failure);
        }
    }
}
