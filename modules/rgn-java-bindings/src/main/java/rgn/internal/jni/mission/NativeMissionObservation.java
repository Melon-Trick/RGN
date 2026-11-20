// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionFact;
import rgn.mission.MissionInstance.Input;
import rgn.mission.MissionInstance.Observation;
import rgn.mission.MissionInstance.ObservationView;

public final class NativeMissionObservation extends NativeCallback {
    private NativeMissionObservation() {}

    private static Reading read(Observation observation, long predicate, Input input, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(observation.read(new Predicate(predicate),
                new View(input, context), context));
        }
    }

    private record View(Input inputValue, NativeQueryContext context) implements ObservationView {
        @Override
        public Input input() {
            context.token();
            return inputValue;
        }

        @Override
        public MissionFact.Reading fact(MissionFact.Id id) {
            return factValue(context.token(), id.value());
        }
    }

    private static native MissionFact.Reading factValue(long token, long id);
}
