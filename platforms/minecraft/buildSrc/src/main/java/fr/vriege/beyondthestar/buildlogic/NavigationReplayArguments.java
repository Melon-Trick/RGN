package fr.vriege.beyondthestar.buildlogic;

import java.util.List;
import org.gradle.api.provider.Property;
import org.gradle.api.tasks.Input;
import org.gradle.process.CommandLineArgumentProvider;

/** Configuration-cache-safe command arguments for one navigation replay invocation. */
public abstract class NavigationReplayArguments implements CommandLineArgumentProvider {
    @Input
    public abstract Property<String> getReplayCase();

    @Input
    public abstract Property<String> getRepetitions();

    @Override
    public Iterable<String> asArguments() {
        return List.of(getReplayCase().get(), getRepetitions().get());
    }
}
