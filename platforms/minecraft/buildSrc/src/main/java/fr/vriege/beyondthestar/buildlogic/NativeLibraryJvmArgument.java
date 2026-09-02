package fr.vriege.beyondthestar.buildlogic;

import java.util.List;
import org.gradle.api.provider.Property;
import org.gradle.api.tasks.Input;
import org.gradle.api.tasks.Optional;
import org.gradle.process.CommandLineArgumentProvider;

/** Configuration-cache-safe JVM property selecting an optional native navigation library. */
public abstract class NativeLibraryJvmArgument implements CommandLineArgumentProvider {
    @Input
    @Optional
    public abstract Property<String> getLibraryPath();

    @Override
    public Iterable<String> asArguments() {
        String path = getLibraryPath().getOrNull();
        return path == null || path.isBlank()
                ? List.of()
                : List.of("-Dbeyondthestars.minecraft.native.library=" + path);
    }
}
