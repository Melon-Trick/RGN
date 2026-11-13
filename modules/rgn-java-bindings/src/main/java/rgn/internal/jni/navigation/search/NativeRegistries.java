// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.support.Status;

/** Immutable actual C++ static/repair registries. Custom factory migration remains open.
 * Builtin map/string and shared_ptr allocations are separate from the peer/control counts. */
public final class NativeRegistries extends NativeOwner {
    public record Build(Status status, long handleBytes, long registryControlBytes,
                        Optional<NativeRegistries> registries) {}
    private NativeRegistries(long handle) { super(handle); }
    public static Build integrated(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative registry handle limit");
        return integratedValue(maximumHandleBytes);
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build integratedValue(long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
