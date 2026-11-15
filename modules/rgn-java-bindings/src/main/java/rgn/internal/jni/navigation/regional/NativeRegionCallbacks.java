// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.support.Revision;

/** Synchronous borrowing only; the same native grant and scope implement every query. */
public final class NativeRegionCallbacks extends NativeCallback {
    private NativeRegionCallbacks() {}
    private static NativeRegionalWorld.Load load(NativeRegionalWorld.Provider provider,
                                                 Revision requested, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(provider.load(requested, context));
        }
    }
    private static RegionalRouteAnchor anchor(NativeRegionalWorld.Topology topology, long state,
                                              long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(topology.anchor(state, context));
        }
    }
    private static RegionalRouteLink link(NativeRegionalWorld.Topology topology, long from,
                                          long target, long action, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(topology.link(from, target, action, context));
        }
    }
    private static RegionalRouteAnchor publicAnchor(PublicRegionalTopology topology, long state,
                                                    long token) {
        try (var context = NativeQueryContext.open(token)) {
            return topology.anchor(state, context);
        }
    }
    private static PublicRegionalTopology.DeclaredLink
    publicLink(PublicRegionalTopology topology, long from, long target, long action, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return topology.link(from, target, action, context);
        }
    }
}
