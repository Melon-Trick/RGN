// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.profile;

import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.movement.HostMovementModel;
import rgn.navigation.profile.NavigationProfile;

/** Internal scoped access to a resolved profile, never an independent resource owner. */
public final class ProfileAccess {
    private ProfileAccess() {}

    public static Borrow borrow(NavigationProfile profile) {
        return new Borrow(NativeNavigationProfile.require(profile));
    }

    /**
     * O(1) temporary Java object per guarded preparation/resolution; no retained map.
     * Native credits/buffers and JVM memory/latency are separate costs.
     * The owner is pinned across Java encoding and synchronous native callbacks.
     */
    public static final class Borrow implements AutoCloseable {
        private NativeNavigationProfile profile;

        private Borrow(NativeNavigationProfile profile) {
            profile.enter();
            this.profile = profile;
        }

        private NativeNavigationProfile active() {
            if (profile == null) {
                throw new IllegalStateException("The navigation profile borrow has ended");
            }
            profile.requireOwner();
            return profile;
        }

        public MemorySegment handle() { return active().handle(); }

        public List<HostMovementModel> modelRoots() { return active().modelRoots(); }
        public long changedStates() { return active().changedStates(); }

        @Override
        public void close() {
            var current = active();
            current.leave();
            profile = null;
        }
    }
}
