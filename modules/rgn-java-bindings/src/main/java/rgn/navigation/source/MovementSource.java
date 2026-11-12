// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.source;

import rgn.movement.MovementModel;

import java.util.Objects;
import java.util.Optional;
import rgn.movement.HostMovementModel;
import rgn.movement.State;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.support.Revision;

/** Host-owned physical topology in one common frame. Calls are synchronous, owner-thread,
 * non-reentrant and serialized across its context. Revision covers topology, canonical states,
 * model directory and request semantics. State IDs include velocity, support and host state;
 * IDs/actions preserve all uint64 bits in Java longs. No per-query progression belongs here. */
public interface MovementSource {
    /** Logical staging/visited bytes per callback, separate from native work/scratch and VM/host
     * allocations. Includes fixed context slots and encoded result/transition visits. */
    record Limits(long maximumCallbackBytes) {
        public Limits {
            if (maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative callback staging limit");
        }
    }
    record Node(Availability status, Optional<State> state) {
        public Node {
            Objects.requireNonNull(status);
            Objects.requireNonNull(state);
        }
    }
    /** model is an index in the supplied immutable catalogue's sorted key order, not its ID.
     * The complete request is validated against that model; catalogue generation presets do not
     * filter a host-proposed request. describe must reproduce expand/incoming under revision. */
    record
        Transition(long from, long target, long action, long model, MovementModel.Request request) {
        public Transition { Objects.requireNonNull(request); }
    }
    record Lookup(Availability status, Optional<Transition> transition) {
        public Lookup {
            Objects.requireNonNull(status);
            Objects.requireNonNull(transition);
        }
    }
    record Presence(Availability status, boolean present) {
        public Presence { Objects.requireNonNull(status); }
    }
    @FunctionalInterface
    interface Sink {
        /** Stop immediately after false. Offers consume native work; sink/context/scratch expire
         * at callback return and cannot be retained or called from a downstream validator. */
        boolean offer(Transition transition);
    }
    /** Constant-time, nonthrowing metadata, coherent throughout an operation. */
    Revision revision();
    Node state(long state, Context context);
    /** READY promises complete enumeration of this state's successors. */
    Availability expand(long state, Sink sink, Context context);
    Lookup describe(long action, Context context);
    /** Optional stable-ID capability required by incremental repair. */
    default Presence presence(long state, Context context) {
        return new Presence(Availability.UNSUPPORTED, false);
    }
    /** Optional complete predecessor enumeration required by incremental repair. */
    default Availability incoming(long state, Sink sink, Context context) {
        return Availability.UNSUPPORTED;
    }
    /** Constant-time, nonthrowing completeness metadata. The default declares a finite complete
     * problem, as in the native contract. Incomplete/streamed hosts must override it: only READY
     * permits NoPath on exhaustion; a known solution needs no global completeness. */
    default Availability exhaustion() { return Availability.READY; }
}
