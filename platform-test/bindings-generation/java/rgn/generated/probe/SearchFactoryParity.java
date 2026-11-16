// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.generated.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;

public final class SearchFactoryParity {
    private static final Revision REVISION = new Revision(71, 1);
    private static final String HOST = "probe.host";

    private static final class Space implements SearchSpace {
        @Override
        public Revision revision() {
            return REVISION;
        }
        @Override
        public Evaluation evaluate(long state, Context context) {
            return new Evaluation(Availability.READY, state == -1, 0);
        }
        @Override
        public Availability expand(long state, Sink sink, Context context) {
            if (state == 0)
                sink.offer(new Transition(-1, -2, 2, 0));
            return Availability.READY;
        }
        @Override
        public Availability exhaustion() {
            return Availability.READY;
        }
    }

    private static final class Factory implements SearchAlgorithm {
        private final String strategy;
        private Context captured;
        private int closed;

        Factory(String strategy) { this.strategy = strategy; }

        @Override
        public State create(Input input, Context context) {
            captured = context;
            require(input.initial() == 0 && input.revision().equals(REVISION) &&
                        context.remainingWork() > 0,
                    "live factory arguments");
            var delegate = context.delegate(strategy, input.limits());
            return new State() {
                @Override
                public Snapshot report() {
                    return delegate.snapshot();
                }
                @Override
                public Snapshot advance(Context callback, long maxExpansions) {
                    return delegate.advance(callback, maxExpansions);
                }
                @Override
                public Status copy(Context callback, PathSink output) {
                    return delegate.copy(callback, output);
                }
                @Override
                public Status cancel() {
                    return Status.READY;
                }
                @Override
                public void close() {
                    closed++;
                }
            };
        }
    }

    private static void require(boolean condition, String description) {
        if (!condition)
            throw new AssertionError(description);
    }

    private static void verifyExpired(SearchAlgorithm.Context context) {
        try {
            context.remainingWork();
            throw new AssertionError("factory view escaped its callback");
        } catch (IllegalStateException | SearchQuery.SearchException expected) {
            // This call must fail while the query owner itself is still live.
        }
    }

    public static void main(String[] args) throws IOException {
        NavigationContext.load(Path.of(args[0]));
        for (var strategy : List.of("rgn.astar", "rgn.dijkstra")) {
            var factory = new Factory(strategy);
            var limits = new SearchRegistry.Limits(4, 256, 10_000, 8192, 65_536, 1);
            var built =
                SearchRegistry.create(limits, new SearchRegistry.DelegationLimits(1, 1, 128));
            try (var registry = built.registry().orElseThrow()) {
                require(registry.add(HOST, factory).status() == Status.READY,
                        "factory registration");
                var request = new SearchQuery.Request(
                    HOST, 0, 128, new SearchQuery.Limits(16, 16, 65_536), 128, 65_536,
                    new SearchQuery.TransportLimits(16_384, 8192, 16));
                try (var query = registry.open(new Space(), request).query().orElseThrow()) {
                    verifyExpired(factory.captured);
                    var report = query.advance(8);
                    require(report.phase() == SearchQuery.Phase.FOUND && report.cost() == 2.0 &&
                                report.pathSize() == 2 && report.statistics().expansions() == 1,
                            "native result");
                    var copy = query.copyPath();
                    require(copy.report().status() == Status.READY && copy.path().size() == 2,
                            "native path copied");
                    var root = copy.path().get(0);
                    var goal = copy.path().get(1);
                    require(root.state() == 0 && root.action().isEmpty() && goal.state() == -1 &&
                                goal.action().orElseThrow() == -2 && goal.cost() == 2.0,
                            "native path preserves IDs, optional action and cost");
                    System.out.println("search-parity " + report.revision().identity() + " " +
                                       report.revision().revision() + " " + report.pathSize() +
                                       " " + report.cost() + " " +
                                       report.statistics().expansions() + " " +
                                       Long.toUnsignedString(root.state()) + " " +
                                       Long.toUnsignedString(goal.state()) + " " +
                                       Long.toUnsignedString(goal.action().orElseThrow()));
                }
                require(factory.closed == 1, "factory state retires once");
            }
        }
    }
}
