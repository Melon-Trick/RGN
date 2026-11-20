// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Optional;
import rgn.internal.jni.mission.NativeActionPlanBuilder;
import rgn.mission.MissionAction.Id;
import rgn.mission.MissionAction.Resource;
import rgn.mission.MissionAction.Schema;
import rgn.mission.MissionAction.Scope;

/** Immutable native action program shared by confined runs and state transitions. */
public interface MissionActionPlan extends AutoCloseable {
    record Limits(long maximumNodes, long maximumDepth, long maximumActions,
                  long maximumClaims, long maximumBytes) {
        public Limits {
            if (maximumNodes < 0 || maximumDepth < 0 || maximumActions < 0 ||
                maximumClaims < 0 || maximumBytes < 0)
                throw new IllegalArgumentException("Negative action plan limit");
        }
    }
    record Build(MissionStatus status, Optional<MissionActionPlan> plan) {}
    record Open(MissionStatus status, Optional<MissionActionRun> run) {}

    static Builder builder(Limits limits, long work, long maximumInputBytes) {
        return NativeActionPlanBuilder.create(limits, work, maximumInputBytes);
    }

    interface Builder extends AutoCloseable {
        Builder action(Schema schema, Resource... resources);
        Builder sequence();
        Builder parallel();
        Builder invoke(Id action, MissionValue input);
        Builder end();
        Build build();
        @Override void close();
    }

    Open open(Scope scope, MissionAction.Limits limits, long work);
    @Override void close();
}
