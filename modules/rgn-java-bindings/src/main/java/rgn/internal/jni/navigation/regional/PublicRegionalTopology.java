// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.jni.movement.MovementValues;
import rgn.mission.RobotRegional;
import rgn.movement.MovementDescription;
import rgn.navigation.regional.RegionalRoute.Host;
import rgn.navigation.regional.RegionalRoute.Request;
import rgn.navigation.search.SearchSpace;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Projects public callbacks onto the existing native search dispatch. */
final class PublicRegionalTopology implements SearchSpace {
    record DeclaredPort(long departure, long arrival, Revision model,
                        MovementDescription description, double duration, String key) {}
    record DeclaredLink(Availability status, Optional<DeclaredPort> port) {}

    private final Host host;
    private final long goal, maximumEdges;
    private final boolean complete;
    private Revision revision;
    private final RobotRegional.Route live;

    PublicRegionalTopology(Request input, Host host) {
        live = null;
        this.host = Objects.requireNonNull(host);
        revision = Objects.requireNonNull(input.topology());
        goal = input.goal();
        maximumEdges = input.limits().maximumEdgesPerExpansion();
        complete = input.complete();
    }

    PublicRegionalTopology(RobotRegional.Route route) {
        live = route;
        host = route.topology();
        goal = route.destination();
        maximumEdges = route.limits().maximumEdgesPerExpansion();
        complete = route.complete();
    }

    @Override public Revision revision() {
        return live == null ? revision : Objects.requireNonNull(live.revision().get());
    }

    void publish(Revision next) { revision = next; }

    @Override public Availability exhaustion() {
        return complete ? Availability.READY : Availability.MISSING_DATA;
    }

    @Override public Evaluation evaluate(long state, Context context) {
        var value = host.evaluate(state, context.remainingWork());
        return new Evaluation(outcome(value.status(), value.work(), context), state == goal,
                              value.heuristic());
    }

    @Override public Availability expand(long state, Sink sink, Context context) {
        // Keep the public capacity debit. N accepted edges use O(N) conversion
        // work and one temporary Transition at a time, beyond the host list.
        if (!context.consume(maximumEdges))
            return Availability.WORK_LIMIT;
        var value = host.expand(state, maximumEdges, context.remainingWork());
        var status = outcome(value.status(), value.work(), context);
        if (status != Availability.READY)
            return status;
        var edges = Objects.requireNonNull(value.edges());
        int count = edges.size();
        if (count < 0)
            return Availability.INVALID;
        if (count > maximumEdges)
            return Availability.MEMORY_LIMIT;
        int read = 0;
        for (var edge : edges) {
            if (read++ == count)
                return Availability.INVALID;
            if (!sink.offer(new Transition(edge.target(), edge.action(), edge.cost(),
                                           edge.priority())))
                return Availability.READY;
        }
        return read == count ? Availability.READY : Availability.INVALID;
    }

    RegionalRouteAnchor anchor(long state, QueryContext context) {
        var value = host.anchor(state, context.remainingWork());
        var status = outcome(value.status(), value.work(), context);
        var anchor = value.anchor();
        return new RegionalRouteAnchor(status, status == Availability.READY && anchor != null
            ? Optional.of(new RegionalAnchor(anchor.region(), anchor.local()))
            : Optional.empty());
    }

    DeclaredLink link(long from, long target, long action, QueryContext context) {
        var value = host.port(from, target, action, context.remainingWork());
        var status = outcome(value.status(), value.work(), context);
        if (status == Availability.READY && value.cataloguePort().isPresent()) {
            var port = value.cataloguePort().orElseThrow();
            return new DeclaredLink(
                status, Optional.of(new DeclaredPort(port.departure(), port.arrival(),
                                                     port.movement().model(), null, port.duration(),
                                                     port.movement().key())));
        }
        return new DeclaredLink(status, status == Availability.READY
            ? value.port().map(port -> {
                  var movement = port.movement();
                  return new DeclaredPort(port.departure(), port.arrival(), movement.model(),
                                          MovementValues.description(movement,
                                                                     OptionalDouble.empty(), false,
                                                                     Optional.empty()),
                                          movement.duration(), null);
              })
            : Optional.empty());
    }

    private static Availability outcome(Status status, long work, QueryContext context) {
        if (work < 0)
            return Availability.INVALID;
        if (!context.consume(work))
            return Availability.WORK_LIMIT;
        return NativeRegionCallbacks.availability(status);
    }
}
