// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Optional;
import rgn.mission.MissionAction.Phase;
import rgn.mission.MissionAction.Poll;
import rgn.mission.MissionAction.Receipt;
import rgn.mission.MissionAction.Statistics;

/** One confined action run. Keep its owner alive through terminal receipts. */
public interface MissionActionRun extends AutoCloseable {
    Poll next(long work);
    MissionStatus receive(Receipt receipt, long work);
    MissionStatus cancel(long work);
    MissionStatus resume(long work);
    Phase phase();
    Statistics statistics();
    Optional<MissionValue> result(long invocation);
    @Override void close();
}
