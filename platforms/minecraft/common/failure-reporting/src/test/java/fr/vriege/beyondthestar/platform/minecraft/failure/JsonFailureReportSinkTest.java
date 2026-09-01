package fr.vriege.beyondthestar.platform.minecraft.failure;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.FailureDetails;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationStatus;
import java.nio.file.Files;
import java.nio.file.Path;
import java.time.Instant;
import java.util.List;
import java.util.Map;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

final class JsonFailureReportSinkTest {
    @Test
    void writesACompleteAtomicJsonArtifact(@TempDir Path temporaryDirectory) throws Exception {
        NavigationFailureReport report = new NavigationFailureReport(
                1,
                "BTS-test",
                Instant.parse("2026-09-01T08:54:28Z"),
                5L,
                "movement-plan",
                new FailureDetails("java.lang.IllegalArgumentException", "bad \"segment\"", List.of("Example.java:1")),
                new NavigationStatus(4L, NavigationPhase.FAILED, null, "movement plan failed"),
                Map.of("modVersion", "0.2.0"),
                null,
                null,
                List.of(),
                List.of(),
                null,
                MovementActuation.idle(),
                MovementKeyChord.idle(),
                null);
        JsonFailureReportSink sink = new JsonFailureReportSink(temporaryDirectory.resolve("reports"));

        String destination = sink.persist(report);

        Path output = Path.of(destination);
        String json = Files.readString(output);
        assertEquals(output.toAbsolutePath().normalize(), Path.of(destination));
        assertTrue(json.contains("\"reportId\": \"BTS-test\""));
        assertTrue(json.contains("\"operation\": \"movement-plan\""));
        assertTrue(json.contains("bad \\\"segment\\\""));
        try (var files = Files.list(sink.directory())) {
            assertFalse(files.anyMatch(path -> path.getFileName().toString().endsWith(".tmp")));
        }
    }
}
