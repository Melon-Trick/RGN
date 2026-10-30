package fr.vriege.rgn.navigation.world;

import fr.vriege.rgn.geometry.Bounds3;
import java.util.Optional;

/** Copied native chunk metadata.
 * @param volumeCount volume owners
 * @param boundaryCount boundary cells
 * @param bounds empty when no volumes remain */
public record ChunkInfo(long volumeCount, long boundaryCount, Optional<Bounds3> bounds) {}
