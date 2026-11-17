// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.List;
import java.util.Objects;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.DestinationRanking;
import rgn.support.Revision;

final class BoundDestinationRanking implements DestinationRanking {
    private final NativeDestinationRanking peer;
    private final List<Entry> entries;
    private final Report report;

    private BoundDestinationRanking(NativeDestinationRanking.Build build) {
        peer = build.ranking();
        entries = build.entries();
        report = build.report();
    }
    static DestinationRanking adopt(NativeDestinationRanking.Build build) {
        var peer = build.ranking();
        if (peer == null)
            throw BoundAgentRequest.failure(build.status(), build.report().work(), build.failure());
        boolean published = false;
        try {
            var result = new BoundDestinationRanking(build);
            published = true;
            return result;
        } finally {
            if (!published)
                peer.close();
        }
    }
    @Override
    public List<Entry> entries() {
        return entries;
    }
    @Override
    public Report report() {
        return report;
    }
    @Override
    public NavigationPlan open(long id, Revision revision) {
        Objects.requireNonNull(revision);
        return BoundAgentRequest.call(() -> BoundPlan.adoptBuild(peer.open(id, revision), false));
    }
    @Override
    public void close() {
        BoundAgentRequest.call(() -> {
            peer.close();
            return null;
        });
    }
}
