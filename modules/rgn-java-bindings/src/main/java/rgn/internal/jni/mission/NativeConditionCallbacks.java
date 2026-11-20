// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionCondition.Source;

public final class NativeConditionCallbacks extends NativeCallback {
    private NativeConditionCallbacks() {}

    private static Reading read(Source source, long predicate, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(source.read(new Predicate(predicate), context));
        }
    }
}
