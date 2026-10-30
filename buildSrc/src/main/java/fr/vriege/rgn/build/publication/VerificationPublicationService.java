package fr.vriege.rgn.build.publication;

import java.io.IOException;
import java.util.List;
import org.gradle.api.file.DirectoryProperty;
import org.gradle.api.provider.Property;
import org.gradle.api.services.BuildService;
import org.gradle.api.services.BuildServiceParameters;

/** Gradle owns invocation lifetime; the repository port owns the filesystem transaction. */
public abstract class VerificationPublicationService
        implements BuildService<VerificationPublicationService.Parameters>, AutoCloseable {
    public interface Parameters extends BuildServiceParameters {
        DirectoryProperty getOutputDirectory();

        Property<String> getGroupId();

        Property<String> getArtifactId();

        Property<String> getVersion();
    }

    private PublicationRepository repository;

    public void prepare(List<PublicationRepository.Artifact> sources) throws IOException {
        if (repository != null)
            throw new PublicationRepository.Failure(
                    PublicationRepository.Reason.ORDERING, "Publication service already prepared", null);
        Parameters parameters = getParameters();
        repository = new LocalPublicationRepository(
                parameters.getOutputDirectory().get().getAsFile().toPath(),
                parameters.getGroupId().get(),
                parameters.getArtifactId().get(),
                parameters.getVersion().get());
        repository.prepare(sources);
    }

    public void commit() throws IOException {
        repository.commit();
    }

    @Override
    public void close() throws IOException {
        if (repository != null) repository.close();
    }
}
