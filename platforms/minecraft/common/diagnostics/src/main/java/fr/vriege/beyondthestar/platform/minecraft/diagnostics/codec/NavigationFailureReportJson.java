package fr.vriege.beyondthestar.platform.minecraft.diagnostics.codec;

import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerCollisionEnvelope;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationFailureReport;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationBlockedEvent;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

public final class NavigationFailureReportJson {
    private NavigationFailureReportJson() {}

    public static String encode(NavigationFailureReport report) {
        Map<String, Object> root = object();
        root.put("schemaVersion", report.schemaVersion());
        root.put("reportId", report.id());
        root.put("capturedAt", report.capturedAt().toString());
        root.put("environment", report.environment());

        Map<String, Object> failure = object();
        failure.put("sequence", report.sequence());
        failure.put("requestId", report.status().requestId());
        failure.put("phase", report.status().phase().name());
        failure.put("operation", report.operation());
        failure.put("type", report.failure().type());
        failure.put("message", report.failure().message());
        failure.put("statusDetail", report.status().detail());
        failure.put("stackTrace", report.failure().stackTrace());
        root.put("failure", failure);

        Map<String, Object> navigation = object();
        navigation.put("target", vector(report.status().target()));
        navigation.put("query", diagnostics(report.queryDiagnostics()));
        navigation.put("nativeMesh", nativeMesh(report.navigationMesh()));
        navigation.put("route", vectors(report.route()));
        navigation.put("executionPlan", segments(report.executionPlan()));
        navigation.put("executionPlanTruncated", report.executionPlanTruncated());
        root.put("navigation", navigation);

        root.put("player", player(report.playerFrame()));
        root.put("movementGuidance", guidance(report.guidance()));
        root.put("movementActuation", actuation(report.actuation()));
        root.put("movementKeyChord", chord(report.keyChord()));
        root.put("lastBlockage", blockage(report.blockage()));
        root.put("replayCase", replayCase(report));

        StringBuilder output = new StringBuilder(4096);
        writeValue(output, root, 0);
        output.append('\n');
        return output.toString();
    }

    private static Map<String, Object> player(PlayerFrame frame) {
        if (frame == null) {
            return null;
        }
        Map<String, Object> result = object();
        result.put("tick", frame.tick());
        result.put("deltaSeconds", frame.deltaSeconds());
        result.put("position", vector(frame.position()));
        result.put("velocity", vector(frame.velocity()));
        result.put("yawDegrees", frame.yawDegrees());
        result.put("pitchDegrees", frame.pitchDegrees());
        result.put("onGround", frame.onGround());
        result.put("horizontalCollision", frame.horizontalCollision());
        result.put("verticalCollision", frame.verticalCollision());
        result.put("movementCapabilities", capabilities(frame.movementCapabilities()));
        result.put("collisionEnvelope", envelope(frame.collisionEnvelope()));
        return result;
    }

    private static Map<String, Object> capabilities(PlayerMovementCapabilities capabilities) {
        Map<String, Object> result = object();
        result.put("stepHeight", capabilities.stepHeight());
        result.put("jumpVelocity", capabilities.jumpVelocity());
        result.put("gravity", capabilities.gravity());
        result.put("movementSpeed", capabilities.movementSpeed());
        result.put("safeFallDistance", capabilities.safeFallDistance());
        return result;
    }

    private static Map<String, Object> envelope(PlayerCollisionEnvelope envelope) {
        Map<String, Object> result = object();
        result.put("radius", envelope.radius());
        result.put("height", envelope.height());
        return result;
    }

    private static Map<String, Object> diagnostics(NavigationQueryDiagnostics diagnostics) {
        if (diagnostics == null) {
            return null;
        }
        Map<String, Object> result = object();
        result.put("requestId", diagnostics.requestId());
        result.put("start", vector(diagnostics.start()));
        result.put("goal", vector(diagnostics.goal()));
        result.put("horizontalProjectionExtent", diagnostics.horizontalProjectionExtent());
        result.put("verticalProjectionExtent", diagnostics.verticalProjectionExtent());
        result.put("polygonCount", diagnostics.polygonCount());
        result.put("walkableTriangleCount", diagnostics.walkableTriangleCount());
        result.put("nearbyTriangleCount", diagnostics.nearbyTriangleCount());
        result.put("nearbyWalkableTriangleCount", diagnostics.nearbyWalkableTriangleCount());
        result.put("outcome", diagnostics.outcome().name());
        result.put("sampledWalkableTriangles", diagnostics.sampledWalkableTriangles());
        return result;
    }

    private static Map<String, Object> nativeMesh(NavigationMeshDebugSnapshot snapshot) {
        if (snapshot == null) {
            return null;
        }
        long explored = snapshot.polygons().stream()
                .filter(NavigationMeshPolygon::explored)
                .count();
        long corridor = snapshot.polygons().stream()
                .filter(NavigationMeshPolygon::corridor)
                .count();
        long startAttached = snapshot.links().stream()
                .filter(link -> link.attachmentKnown() && link.startAttached())
                .count();
        long endAttached = snapshot.links().stream()
                .filter(link -> link.attachmentKnown() && link.endAttached())
                .count();
        long fullyAttached = snapshot.fullyAttachedLinkCount();
        long detached = snapshot.detachedLinkCount();

        Map<String, Object> result = object();
        result.put("queryState", snapshot.queryState().name());
        result.put("extractionFailure", snapshot.extractionFailure().name());
        result.put("connectivityAssessment", connectivityAssessment(snapshot));
        result.put("queryStart", vector(snapshot.queryStart()));
        result.put("queryGoal", vector(snapshot.queryGoal()));
        result.put(
                "projectedStart",
                snapshot.projectedStart()
                        .map(NavigationFailureReportJson::vector)
                        .orElse(null));
        result.put(
                "projectedGoal",
                snapshot.projectedGoal()
                        .map(NavigationFailureReportJson::vector)
                        .orElse(null));
        result.put("tileCount", snapshot.tiles().size());
        result.put("polygonCount", snapshot.polygons().size());
        result.put("exploredPolygonCount", explored);
        result.put("corridorPolygonCount", snapshot.corridorPolygonCount());
        result.put("annotatedCorridorPolygonCount", corridor);
        result.put("startPolygon", rolePolygon(snapshot, NavigationMeshPolygon::start));
        result.put("goalPolygon", rolePolygon(snapshot, NavigationMeshPolygon::goal));
        result.put("frontierPolygon", rolePolygon(snapshot, NavigationMeshPolygon::frontier));
        result.put("generatedLinkCount", snapshot.generatedLinkCount());
        result.put("generatedLinkCapacity", snapshot.generatedLinkCapacity());
        result.put("generatedLinkLimitReached", snapshot.generatedLinkLimitReached());
        result.put(
                "streaming",
                snapshot.streaming().map(NavigationFailureReportJson::streaming).orElse(null));
        result.put("storedLinkCount", snapshot.links().size());
        result.put("startAttachedLinkCount", startAttached);
        result.put("endAttachedLinkCount", endAttached);
        result.put("fullyAttachedLinkCount", fullyAttached);
        result.put("detachedLinkCount", detached);
        result.put("unknownAttachmentLinkCount", snapshot.unknownAttachmentLinkCount());
        result.put("detachedLinksNearestGoal", detachedLinksNearestGoal(snapshot));
        return result;
    }

    private static Map<String, Object> streaming(
            fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationStreamingSnapshot snapshot) {
        Map<String, Object> result = object();
        result.put("revision", snapshot.revision());
        result.put("inputTriangleCount", snapshot.inputTriangleCount());
        result.put("activeTileCount", snapshot.activeTileCount());
        result.put("unchangedTileCount", snapshot.unchangedTileCount());
        result.put("rebuiltTileCount", snapshot.rebuiltTileCount());
        result.put("removedTileCount", snapshot.removedTileCount());
        result.put("pendingRefinementCount", snapshot.pendingRefinementCount());
        result.put("partitionNanoseconds", snapshot.partitionNanoseconds());
        result.put("coarseBuildNanoseconds", snapshot.coarseBuildNanoseconds());
        result.put("publicationNanoseconds", snapshot.publicationNanoseconds());
        result.put("totalNanoseconds", snapshot.totalNanoseconds());
        return result;
    }

    private static String connectivityAssessment(NavigationMeshDebugSnapshot snapshot) {
        return switch (snapshot.queryState()) {
            case START_PROJECTION_FAILED -> "START_NOT_PROJECTED";
            case GOAL_PROJECTION_FAILED -> "GOAL_NOT_PROJECTED";
            case CORRIDOR_FAILED -> "START_GOAL_GRAPH_DISCONNECTED";
            case CORRIDOR_PARTIAL -> "ONLY_PARTIAL_CORRIDOR_REACHED";
            case BUDGET_EXCEEDED -> "QUERY_BUDGET_EXCEEDED";
            case PATH_EXTRACTION_FAILED -> "CORRIDOR_FOUND_BUT_PATH_EXTRACTION_FAILED";
            case SUCCESS -> "START_GOAL_CONNECTED";
            case NONE -> "NO_QUERY_CAPTURED";
        };
    }

    private static Map<String, Object> rolePolygon(
            NavigationMeshDebugSnapshot snapshot, java.util.function.Predicate<NavigationMeshPolygon> role) {
        return snapshot.polygons().stream()
                .filter(role)
                .findFirst()
                .map(polygon -> {
                    Map<String, Object> value = object();
                    value.put("reference", Long.toUnsignedString(polygon.reference()));
                    value.put("center", vector(polygonCenter(polygon)));
                    value.put("explored", polygon.explored());
                    value.put("corridor", polygon.corridor());
                    return value;
                })
                .orElse(null);
    }

    private static List<Object> detachedLinksNearestGoal(NavigationMeshDebugSnapshot snapshot) {
        WorldVector goal = snapshot.projectedGoal().orElse(snapshot.queryGoal());
        return snapshot.links().stream()
                .filter(link -> link.attachmentKnown() && !link.fullyAttached())
                .sorted(Comparator.comparingDouble(link -> endpointDistanceSquared(link, goal)))
                .limit(64L)
                .map(link -> detachedLink(link, goal))
                .map(value -> (Object) value)
                .toList();
    }

    private static Map<String, Object> detachedLink(NavigationMeshLink link, WorldVector goal) {
        Map<String, Object> value = object();
        value.put("identifier", Long.toUnsignedString(link.identifier()));
        value.put("start", vector(link.start()));
        value.put("end", vector(link.end()));
        value.put("attachmentKnown", link.attachmentKnown());
        value.put("startAttached", link.startAttached());
        value.put("endAttached", link.endAttached());
        value.put("bidirectional", link.bidirectional());
        value.put("distanceToGoal", Math.sqrt(endpointDistanceSquared(link, goal)));
        return value;
    }

    private static double endpointDistanceSquared(NavigationMeshLink link, WorldVector target) {
        return Math.min(distanceSquared(link.start(), target), distanceSquared(link.end(), target));
    }

    private static double distanceSquared(WorldVector left, WorldVector right) {
        double x = left.x() - right.x();
        double y = left.y() - right.y();
        double z = left.z() - right.z();
        return x * x + y * y + z * z;
    }

    private static WorldVector polygonCenter(NavigationMeshPolygon polygon) {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        for (WorldVector vertex : polygon.vertices()) {
            x += vertex.x();
            y += vertex.y();
            z += vertex.z();
        }
        double divisor = polygon.vertices().size();
        return new WorldVector(x / divisor, y / divisor, z / divisor);
    }

    private static List<Object> vectors(List<WorldVector> vectors) {
        List<Object> result = new ArrayList<>(vectors.size());
        vectors.forEach(value -> result.add(vector(value)));
        return result;
    }

    private static Map<String, Object> vector(WorldVector vector) {
        if (vector == null) {
            return null;
        }
        Map<String, Object> result = object();
        result.put("x", vector.x());
        result.put("y", vector.y());
        result.put("z", vector.z());
        return result;
    }

    private static List<Object> segments(List<MovementPlanSegment> segments) {
        List<Object> result = new ArrayList<>(segments.size());
        for (MovementPlanSegment segment : segments) {
            Map<String, Object> value = object();
            value.put("index", segment.index());
            value.put("from", vector(segment.from()));
            value.put("to", vector(segment.to()));
            value.put("mode", segment.mode().name());
            value.put("curveSamples", segment.curveSamples());
            value.put(
                    "points",
                    segment.points().stream()
                            .map(NavigationFailureReportJson::vector)
                            .toList());
            result.add(value);
        }
        return result;
    }

    private static Map<String, Object> guidance(MovementGuidance guidance) {
        if (guidance == null) {
            return null;
        }
        Map<String, Object> result = object();
        result.put("nativeTarget", vector(guidance.nativeTarget()));
        result.put("executionTarget", vector(guidance.executionTarget()));
        result.put("routeProjection", guidance.projectionKnown() ? vector(guidance.routeProjection()) : null);
        result.put("crossTrackError", guidance.projectionKnown() ? guidance.crossTrackError() : null);
        result.put("pathPointIndex", guidance.pathPointIndex());
        result.put("segmentIndex", guidance.segmentIndex());
        result.put("mode", guidance.mode().name());
        result.put("jump", guidance.jump());
        result.put("corridorExceeded", guidance.projectionKnown() ? guidance.corridorExceeded() : null);
        return result;
    }

    private static Map<String, Object> actuation(MovementActuation actuation) {
        Map<String, Object> result = object();
        result.put("forward", actuation.forward());
        result.put("strafe", actuation.strafe());
        result.put("jump", actuation.jump());
        result.put("sprint", actuation.sprint());
        result.put("crouch", actuation.crouch());
        result.put("active", actuation.active());
        return result;
    }

    private static Map<String, Object> chord(MovementKeyChord chord) {
        Map<String, Object> result = object();
        result.put("forward", chord.forward());
        result.put("strafe", chord.strafe());
        return result;
    }

    private static Map<String, Object> blockage(NavigationBlockedEvent blockage) {
        if (blockage == null) {
            return null;
        }
        Map<String, Object> result = object();
        result.put("sequence", blockage.sequence());
        result.put("requestId", blockage.requestId());
        result.put("position", vector(blockage.position()));
        result.put("remainingDistance", blockage.remainingDistance());
        result.put("pathPointIndex", blockage.pathPointIndex());
        result.put("cause", blockage.cause().name());
        return result;
    }

    private static Map<String, Object> replayCase(NavigationFailureReport report) {
        if (report.replayCase() == null) {
            return null;
        }
        Map<String, Object> result = object();
        result.put("schemaVersion", report.replayCase().schemaVersion());
        result.put("profile", report.replayCase().profile());
        result.put("file", report.id() + ".btscase");
        result.put("triangleCount", report.replayCase().geometry().triangleCount());
        result.put("observedOperation", report.replayCase().observedOperation());
        result.put("settings", report.replayCase().settings().properties());
        return result;
    }

    private static Map<String, Object> object() {
        return new LinkedHashMap<>();
    }

    private static void writeValue(StringBuilder output, Object value, int depth) {
        if (value == null) {
            output.append("null");
        } else if (value instanceof String string) {
            writeString(output, string);
        } else if (value instanceof Number || value instanceof Boolean) {
            output.append(value);
        } else if (value instanceof Map<?, ?> map) {
            writeObject(output, map, depth);
        } else if (value instanceof Iterable<?> values) {
            writeArray(output, values, depth);
        } else if (value instanceof float[] values) {
            writeFloatArray(output, values, depth);
        } else {
            throw new IllegalArgumentException(
                    "unsupported JSON value: " + value.getClass().getName());
        }
    }

    private static void writeObject(StringBuilder output, Map<?, ?> values, int depth) {
        output.append('{');
        boolean first = true;
        for (Map.Entry<?, ?> entry : values.entrySet()) {
            if (!first) {
                output.append(',');
            }
            newlineAndIndent(output, depth + 1);
            writeString(output, entry.getKey().toString());
            output.append(": ");
            writeValue(output, entry.getValue(), depth + 1);
            first = false;
        }
        if (!values.isEmpty()) {
            newlineAndIndent(output, depth);
        }
        output.append('}');
    }

    private static void writeArray(StringBuilder output, Iterable<?> values, int depth) {
        output.append('[');
        boolean first = true;
        for (Object value : values) {
            if (!first) {
                output.append(',');
            }
            newlineAndIndent(output, depth + 1);
            writeValue(output, value, depth + 1);
            first = false;
        }
        if (!first) {
            newlineAndIndent(output, depth);
        }
        output.append(']');
    }

    private static void writeFloatArray(StringBuilder output, float[] values, int depth) {
        output.append('[');
        for (int index = 0; index < values.length; ++index) {
            if (index != 0) {
                output.append(',');
            }
            if (index % 9 == 0) {
                newlineAndIndent(output, depth + 1);
            } else {
                output.append(' ');
            }
            output.append(values[index]);
        }
        if (values.length != 0) {
            newlineAndIndent(output, depth);
        }
        output.append(']');
    }

    private static void newlineAndIndent(StringBuilder output, int depth) {
        output.append('\n');
        output.append("  ".repeat(depth));
    }

    private static void writeString(StringBuilder output, String value) {
        output.append('"');
        for (int index = 0; index < value.length(); ++index) {
            char character = value.charAt(index);
            switch (character) {
                case '"' -> output.append("\\\"");
                case '\\' -> output.append("\\\\");
                case '\b' -> output.append("\\b");
                case '\f' -> output.append("\\f");
                case '\n' -> output.append("\\n");
                case '\r' -> output.append("\\r");
                case '\t' -> output.append("\\t");
                default -> {
                    if (character < 0x20) {
                        output.append(String.format(java.util.Locale.ROOT, "\\u%04x", (int) character));
                    } else {
                        output.append(character);
                    }
                }
            }
        }
        output.append('"');
    }
}
