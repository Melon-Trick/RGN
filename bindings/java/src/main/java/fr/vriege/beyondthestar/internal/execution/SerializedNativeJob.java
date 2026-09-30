package fr.vriege.beyondthestar.internal.execution;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.function.Function;

/** Serializes ordinary job operations without blocking independently borrowed cancellation. */
public abstract class SerializedNativeJob extends NativeResource {
    private final Object operations = new Object();

    protected SerializedNativeJob(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    protected final <T> T exclusive(Function<MemorySegment, T> operation) {
        synchronized (operations) {
            return withBorrowedHandle(operation);
        }
    }
}
