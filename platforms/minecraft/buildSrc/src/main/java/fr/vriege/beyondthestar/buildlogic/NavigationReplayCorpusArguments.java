package fr.vriege.beyondthestar.buildlogic;

import java.util.List;
import org.gradle.api.provider.Property;
import org.gradle.api.tasks.Input;
import org.gradle.process.CommandLineArgumentProvider;

/** Configuration-cache-safe command arguments for a navigation replay corpus. */
public abstract class NavigationReplayCorpusArguments implements CommandLineArgumentProvider {
    @Input
    public abstract Property<String> getReplayCorpus();

    @Override
    public Iterable<String> asArguments() {
        return List.of(getReplayCorpus().get());
    }
}
