package fr.vriege.beyondthestar.platform.minecraft.diagnostics.model;

import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.FailureDetails;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationBlockedEvent;
import java.time.Instant;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;

/** Bounded, immutable evidence captured when navigation enters a failed state. */
public record NavigationFailureReport(
        int schemaVersion,
        String id,
        Instant capturedAt,
        long sequence,
        String operation,
        FailureDetails failure,
        NavigationStatus status,
        Map<String, String> environment,
        PlayerFrame playerFrame,
        NavigationQueryDiagnostics queryDiagnostics,
        NavigationMeshDebugSnapshot navigationMesh,
        List<WorldVector> route,
        List<MovementPlanSegment> executionPlan,
        boolean executionPlanTruncated,
        MovementGuidance guidance,
        MovementActuation actuation,
        MovementKeyChord keyChord,
        NavigationBlockedEvent blockage,
        NavigationReplayCase replayCase) {
    public static final int CURRENT_SCHEMA_VERSION = 5;

    public NavigationFailureReport {
        if (schemaVersion <= 0 || sequence < 0L) {
            throw new IllegalArgumentException("report schema and sequence must be positive");
        }
        id = Objects.requireNonNull(id, "id");
        capturedAt = Objects.requireNonNull(capturedAt, "capturedAt");
        operation = Objects.requireNonNull(operation, "operation");
        failure = Objects.requireNonNull(failure, "failure");
        status = Objects.requireNonNull(status, "status");
        environment =
                Collections.unmodifiableMap(new LinkedHashMap<>(Objects.requireNonNull(environment, "environment")));
        route = List.copyOf(Objects.requireNonNull(route, "route"));
        executionPlan = List.copyOf(Objects.requireNonNull(executionPlan, "executionPlan"));
        actuation = Objects.requireNonNull(actuation, "actuation");
        keyChord = Objects.requireNonNull(keyChord, "keyChord");
    }
}
