// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.support;

/** Shared Thread identity checks for native-owned typed callback bridges. No root map or peer. */
public abstract class NativeCallback {
    protected NativeCallback() {}
    protected static Thread currentThread() { return Thread.currentThread(); }
    protected static void requireOwner(Thread owner) {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Native callback belongs to another Java thread");
    }
}
