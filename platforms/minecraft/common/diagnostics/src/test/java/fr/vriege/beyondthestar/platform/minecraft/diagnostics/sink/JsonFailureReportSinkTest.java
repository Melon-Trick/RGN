package fr.vriege.beyondthestar.platform.minecraft.diagnostics.sink;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.FailureDetails;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshQueryState;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationPathExtractionFailure;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationStreamingSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationFailureReport;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import java.nio.file.Files;
import java.nio.file.Path;
import java.time.Instant;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

final class JsonFailureReportSinkTest {
    @Test
    void writesACompleteAtomicJsonArtifact(@TempDir Path temporaryDirectory) throws Exception {
        WorldVector replayStart = new WorldVector(1.0, 64.0, 2.0);
        WorldVector replayGoal = new WorldVector(3.0, 63.0, 4.0);
        WorldGeometry replayGeometry = new WorldGeometry(
                new WorldVector(0.0, 60.0, 0.0), new WorldVector(5.0, 68.0, 5.0), replayGoal, true, new float[] {
                    0.0F, 64.0F, 0.0F, 1.0F, 64.0F, 0.0F, 0.0F, 64.0F, 1.0F
                });
        PlayerFrame replayPlayer =
                new PlayerFrame(1L, 0.05F, replayStart, WorldVector.ZERO, 0.0F, 0.0F, true, false, false);
        NavigationReplayCase replayCase = new NavigationReplayCase(
                NavigationReplayCase.CURRENT_SCHEMA_VERSION,
                "BTS-test",
                NavigationReplayCase.MINECRAFT_GROUND_PROFILE,
                "movement-plan",
                IllegalArgumentException.class.getName(),
                replayGeometry,
                replayPlayer,
                replayGoal,
                0.35,
                MinecraftNavigationSettings.defaults());
        NavigationFailureReport report = new NavigationFailureReport(
                NavigationFailureReport.CURRENT_SCHEMA_VERSION,
                "BTS-test",
                Instant.parse("2026-09-01T08:54:28Z"),
                5L,
                "movement-plan",
                new FailureDetails("java.lang.IllegalArgumentException", "bad \"segment\"", List.of("Example.java:1")),
                new NavigationStatus(4L, NavigationPhase.FAILED, null, "movement plan failed"),
                Map.of("modVersion", "0.2.0"),
                null,
                null,
                debugSnapshot(),
                List.of(),
                List.of(),
                true,
                null,
                MovementActuation.idle(),
                MovementKeyChord.idle(),
                null,
                replayCase);
        JsonFailureReportSink sink = new JsonFailureReportSink(temporaryDirectory.resolve("reports"));

        String destination = sink.persist(report);

        Path output = Path.of(destination);
        String json = Files.readString(output);
        assertTrue(json.contains("\"executionPlanTruncated\": true"));
        assertEquals(output.toAbsolutePath().normalize(), Path.of(destination));
        assertTrue(json.contains("\"reportId\": \"BTS-test\""));
        assertTrue(json.contains("\"operation\": \"movement-plan\""));
        assertTrue(json.contains("bad \\\"segment\\\""));
        assertTrue(json.contains("\"connectivityAssessment\": \"START_GOAL_GRAPH_DISCONNECTED\""));
        assertTrue(json.contains("\"extractionFailure\": \"NONE\""));
        assertTrue(json.contains("\"generatedLinkLimitReached\": true"));
        assertTrue(json.contains("\"pendingRefinementCount\": 3"));
        assertTrue(json.contains("\"detachedLinkCount\": 1"));
        assertTrue(json.contains("\"startAttached\": true"));
        assertTrue(json.contains("\"endAttached\": false"));
        assertTrue(json.contains("\"file\": \"BTS-test.btscase\""));
        assertTrue(Files.isRegularFile(sink.directory().resolve("BTS-test.btscase")));
        try (var files = Files.list(sink.directory())) {
            assertFalse(files.anyMatch(path -> path.getFileName().toString().contains(".tmp")));
        }
    }

    private static NavigationMeshDebugSnapshot debugSnapshot() {
        WorldVector start = new WorldVector(1.0, 64.0, 2.0);
        WorldVector goal = new WorldVector(3.0, 63.0, 4.0);
        return new NavigationMeshDebugSnapshot(
                NavigationMeshQueryState.CORRIDOR_FAILED,
                NavigationPathExtractionFailure.NONE,
                start,
                goal,
                Optional.of(start),
                Optional.of(goal),
                0L,
                8_192L,
                8_192L,
                Optional.of(new NavigationStreamingSnapshot(7L, 250_000L, 64L, 60L, 4L, 0L, 3L, 11L, 12L, 13L, 36L)),
                List.of(),
                List.of(),
                List.of(new NavigationMeshLink(start, goal, 0.5, 73L, false, false, true, true, false)));
    }
}
