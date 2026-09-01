package fr.vriege.beyondthestar.buildlogic;

import org.gradle.api.services.BuildService;
import org.gradle.api.services.BuildServiceParameters;

/** Limits formatter classloader use while leaving compilation and tests parallel. */
public abstract class SpotlessSerializationService implements BuildService<BuildServiceParameters.None>, AutoCloseable {
    @Override
    public void close() {}
}
