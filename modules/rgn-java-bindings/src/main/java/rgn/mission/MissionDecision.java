// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.mission.NativeDecisionBuilder;
import rgn.mission.MissionCondition.Source;

/** Ordered native branches, evaluated over one condition source. */
public interface MissionDecision extends AutoCloseable {
    record Branch(long value) {}
    record Limits(long maximumBranches, long maximumBytes) {
        public Limits {
            if (maximumBranches < 0 || maximumBytes < 0)
                throw new IllegalArgumentException("Negative mission decision limit");
        }
    }
    record Build(MissionStatus status, Optional<MissionDecision> decision) {}
    record Selection(MissionStatus status, Optional<Branch> branch, OptionalLong guard,
                     MissionStatistics statistics, Optional<Throwable> cause) {
        private Selection(MissionStatus status, Optional<Branch> branch, long guard,
                          MissionStatistics statistics, Optional<Throwable> cause) {
            this(status, branch, guard < 0 ? OptionalLong.empty() : OptionalLong.of(guard),
                 statistics, cause);
        }
    }

    static Builder builder(Limits limits, long work) {
        return NativeDecisionBuilder.create(limits, work);
    }

    interface Builder extends AutoCloseable {
        Builder ifThen(MissionCondition condition, Branch branch);
        Builder elseIf(MissionCondition condition, Branch branch);
        Builder otherwise(Branch branch);
        Builder onUnknown(Branch branch);
        Build build();
        @Override void close();
    }

    Selection select(Source source, long work, long maximumScratchBytes);
    @Override void close();
}
