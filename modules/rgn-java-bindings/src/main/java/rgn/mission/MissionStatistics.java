// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

/** Credits consumed by the native call and peak bytes in its scratch quota. */
public record MissionStatistics(long work, long peakScratchBytes) {}
