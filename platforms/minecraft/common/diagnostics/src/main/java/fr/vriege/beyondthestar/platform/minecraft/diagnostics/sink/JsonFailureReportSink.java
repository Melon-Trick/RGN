package fr.vriege.beyondthestar.platform.minecraft.diagnostics.sink;

import fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec.NavigationFailureReportJson;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec.NavigationReplayCaseCodec;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationFailureReport;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.AtomicMoveNotSupportedException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.util.Objects;

/** Writes human-readable JSON reports using an atomic move when the filesystem supports it. */
public final class JsonFailureReportSink implements FailureReportSink {
    private final Path directory;

    public JsonFailureReportSink(Path directory) {
        this.directory =
                Objects.requireNonNull(directory, "directory").toAbsolutePath().normalize();
    }

    public Path directory() {
        return directory;
    }

    @Override
    public String persist(NavigationFailureReport report) throws IOException {
        Objects.requireNonNull(report, "report");
        Files.createDirectories(directory);
        Path destination = directory.resolve(report.id() + ".json");
        Path temporary = Files.createTempFile(directory, "." + report.id() + "-", ".tmp");
        Path replayDestination = directory.resolve(report.id() + ".btscase");
        Path replayTemporary = null;
        try {
            Files.writeString(temporary, NavigationFailureReportJson.encode(report), StandardCharsets.UTF_8);
            if (report.replayCase() != null) {
                replayTemporary = Files.createTempFile(directory, "." + report.id() + "-", ".btscase.tmp");
                try (var output = Files.newOutputStream(replayTemporary)) {
                    NavigationReplayCaseCodec.write(output, report.replayCase());
                }
                moveAtomically(replayTemporary, replayDestination);
                replayTemporary = null;
            }
            moveAtomically(temporary, destination);
        } catch (IOException failure) {
            try {
                Files.deleteIfExists(temporary);
                if (replayTemporary != null) {
                    Files.deleteIfExists(replayTemporary);
                }
            } catch (IOException cleanupFailure) {
                failure.addSuppressed(cleanupFailure);
            }
            throw failure;
        }
        return destination.toString();
    }

    private static void moveAtomically(Path source, Path destination) throws IOException {
        try {
            Files.move(source, destination, StandardCopyOption.ATOMIC_MOVE);
        } catch (AtomicMoveNotSupportedException ignored) {
            Files.move(source, destination);
        }
    }
}
