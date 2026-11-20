// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.mission.NativeConditionBuilder;
import rgn.support.QueryContext;

/** Immutable native condition with a thread-confined Java owner. */
public interface MissionCondition extends AutoCloseable {
    /** The long carries all 64 identity bits. */
    record Predicate(long value) {}
    enum Truth { FALSE, TRUE, UNKNOWN }

    record Reading(MissionStatus status, Optional<Truth> truth) {
        public Reading {
            Objects.requireNonNull(status);
            Objects.requireNonNull(truth);
            if ((status == MissionStatus.READY) != truth.isPresent())
                throw new IllegalArgumentException("Condition reading status and truth disagree");
        }
        public static Reading observed(Truth truth) {
            return new Reading(MissionStatus.READY, Optional.of(truth));
        }
        public static Reading unavailable(MissionStatus status) {
            return new Reading(status, Optional.empty());
        }
    }

    @FunctionalInterface
    interface Source {
        Reading read(Predicate predicate, QueryContext context);
    }

    record Limits(long maximumNodes, long maximumDepth, long maximumBytes) {
        public Limits {
            if (maximumNodes < 0 || maximumDepth < 0 || maximumBytes < 0)
                throw new IllegalArgumentException("Negative mission condition limit");
        }
    }
    record Evaluation(Reading reading, MissionStatistics statistics, Optional<Throwable> cause) {}
    record Build(MissionStatus status, Optional<MissionCondition> condition) {}

    static Builder builder(Limits limits, long work) {
        return NativeConditionBuilder.create(limits, work);
    }

    interface Builder extends AutoCloseable {
        Builder all();
        Builder any();
        Builder negate();
        Builder exclusiveOr();
        Builder exactlyOne();
        Builder test(Predicate predicate);
        Builder end();
        Build build();
        @Override void close();
    }

    Evaluation evaluate(Source source, long work, long maximumScratchBytes);
    @Override void close();
}
