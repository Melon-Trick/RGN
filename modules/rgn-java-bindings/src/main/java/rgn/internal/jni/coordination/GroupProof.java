// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;

import java.util.List;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.support.Status;

/** Shared input checks for start and stop proofs. */
final class GroupProof {
    private GroupProof() {}
    static NativePopulation snapshot(AvoidanceSnapshot snapshot) {
        if (!(snapshot instanceof NativePopulation population))
            throw new IllegalArgumentException("An RGN-built avoidance snapshot is required");
        try {
            population.checkOpen();
            return population;
        } catch (WrongThreadException failure) {
            throw new IllegalStateException("RGN avoidance snapshot belongs to another thread",
                                            failure);
        } catch (IllegalStateException failure) {
            throw new IllegalStateException("RGN avoidance snapshot is closed or engaged", failure);
        }
    }

    // List sizes only: O(1) extra space and no element borrow before native admission.
    static Status rawStatus(List<Actor> actors, List<?> members, Limits limits) {
        if (NativeRawQuery.ownerCallActive())
            return Status.REENTRANT;
        int count = members.size();
        int actorCount = actors.size();
        if (count < 2 || actorCount < count)
            return Status.INVALID;
        if (count > limits.maximumMembers() || actorCount > limits.maximumActors() ||
            limits.maximumBytes() == 0)
            return Status.MEMORY_LIMIT;
        return Status.READY;
    }
}
