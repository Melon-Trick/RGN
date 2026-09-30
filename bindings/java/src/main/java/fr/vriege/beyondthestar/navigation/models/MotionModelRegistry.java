package fr.vriege.beyondthestar.navigation.models;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** Owned registry. Registrations and resolved handles independently retain their models.
 * Serialize compound operations (including reading ids) with mutations. */
@SuppressWarnings("exports")
public final class MotionModelRegistry extends NativeResource {
    /** Infrastructure constructor.
     * @param functions ABI
     * @param handle owned registry
     * @hidden */
    public MotionModelRegistry(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Registers an unused nonzero unsigned identifier.
     * @param id identity
     * @param model retained model */
    public void register(long id, MotionModel model) {
        nativeFunctions().model().motionModelRegistryRegister(handle(), id, handleOf(model));
    }
    /** Removes a registration.
     * @param id identity
     * @return whether it existed */
    public boolean unregister(long id) {
        int status = nativeFunctions().model().motionModelRegistryUnregister(handle(), id);
        if (status == NativeStatus.NOT_READY.nativeValue()) return false;
        nativeFunctions().check(status);
        return true;
    }
    /** Resolves an independently owned model.
     * @param id identity
     * @return handle, or empty */
    public Optional<MotionModel> resolve(long id) {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(ADDRESS);
            int status = nativeFunctions().model().motionModelRegistryResolve(handle(), id, output);
            if (status == NativeStatus.NOT_READY.nativeValue()) return Optional.empty();
            nativeFunctions().check(status);
            return Optional.of(MotionModels.wrap(nativeFunctions(), output.get(ADDRESS, 0)));
        }
    }
    /** Returns identities sorted in unsigned native order.
     * @return owned array */
    public long[] ids() {
        try (Arena arena = Arena.ofConfined()) {
            var count = arena.allocate(JAVA_LONG);
            nativeFunctions().model().motionModelRegistryCopyIds(handle(), MemorySegment.NULL, 0, count);
            int size = Math.toIntExact(count.get(JAVA_LONG, 0));
            var values = arena.allocate(Math.max(1, size) * 8L, 8);
            nativeFunctions().model().motionModelRegistryCopyIds(handle(), values, size, count);
            long[] result = new long[Math.toIntExact(count.get(JAVA_LONG, 0))];
            for (int i = 0; i < result.length; i++) result[i] = values.get(JAVA_LONG, i * 8L);
            return result;
        }
    }
    /** Removes registrations; previously resolved handles remain usable. */
    public void clear() {
        nativeFunctions().model().motionModelRegistryClear(handle());
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().model().motionModelRegistryDestroy(value);
    }
}
