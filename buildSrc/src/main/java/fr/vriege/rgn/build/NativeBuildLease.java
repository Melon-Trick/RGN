package fr.vriege.rgn.build;

import org.gradle.api.services.BuildService;
import org.gradle.api.services.BuildServiceParameters;

/** Serializes CMake/CTest writers sharing one configured tree within a Gradle invocation. */
public abstract class NativeBuildLease implements BuildService<BuildServiceParameters.None> {}
