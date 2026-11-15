// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;

import java.util.AbstractList;
import java.util.Iterator;
import java.util.List;
import java.util.function.Function;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Status;

/** Shared routing while both proof representations have public producers. */
public final class GroupProof {
    private GroupProof() {}
    static NativePopulation snapshot(AvoidanceSnapshot snapshot) {
        try {
            return NativePopulation.nativeValue(snapshot);
        } catch (WrongThreadException failure) {
            throw new IllegalStateException("RGN avoidance snapshot belongs to another thread",
                                            failure);
        } catch (IllegalStateException failure) {
            throw new IllegalStateException("RGN avoidance snapshot is closed or engaged", failure);
        }
    }

    public static <M> Report verifyRaw(List<Actor> actors, List<M> members, Limits limits,
                                       Function<M, MovementExecution> owner,
                                       Function<List<M>, Report> jni,
                                       Function<List<M>, Report> c25) {
        if (NativeRawQuery.ownerCallActive())
            return new Report(Status.REENTRANT, 0, 0);
        int count = members.size();
        int actorCount = actors.size();
        if (count < 2 || actorCount < count)
            return new Report(Status.INVALID, 0, 0);
        if (count > limits.maximumMembers() || actorCount > limits.maximumActors() ||
            limits.maximumBytes() == 0)
            return new Report(Status.MEMORY_LIMIT, 0, 0);
        var tail = members.iterator();
        if (!tail.hasNext())
            return new Report(Status.INVALID, 0, 0);
        var first = tail.next();
        // One routing read, replayed to the verifier. O(1) transient Java
        // storage, no full list scan/copy or grant before the backend checks.
        // Each verifier still authenticates every authoritative member.
        List<M> input = new AbstractList<>() {
            @Override
            public int size() {
                return count;
            }
            @Override
            public M get(int index) {
                return index == 0 ? first : members.get(index);
            }
            @Override
            public Iterator<M> iterator() {
                return new Iterator<>() {
                    private boolean head = true;
                    @Override
                    public boolean hasNext() {
                        return head || tail.hasNext();
                    }
                    @Override
                    public M next() {
                        if (!head)
                            return tail.next();
                        head = false;
                        return first;
                    }
                };
            }
        };
        return (owner.apply(first) instanceof BoundExecution ? jni : c25).apply(input);
    }
}
