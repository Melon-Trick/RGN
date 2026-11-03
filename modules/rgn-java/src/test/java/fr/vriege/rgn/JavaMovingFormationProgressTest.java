package fr.vriege.rgn;

import fr.vriege.rgn.geometry.NavigationTransform;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.FormationShape;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovingFormationAgent;
import fr.vriege.rgn.navigation.movement.MovingFormationConfig;
import fr.vriege.rgn.navigation.movement.MovingFormationMode;
import fr.vriege.rgn.navigation.movement.MovingFormationProgram;
import fr.vriege.rgn.navigation.movement.MovingFormationResult;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.UncheckedIOException;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.Objects;

/** The C ABI reads this same frozen corpus; Java never reconstructs slot geometry. */
final class JavaMovingFormationProgressTest {
    private JavaMovingFormationProgressTest() {}

    private record Case(
            int category,
            int variant,
            float scale,
            long maximumSteps,
            int status,
            int failure,
            Vec3 root,
            Vec3 end,
            Vec3 forward,
            Vec3 up,
            List<Vec3> observed,
            List<Vec3> target,
            Vec3 velocity) {}

    private record Prepared(
            MovingFormationResult timeline, MovingFormationProgram program, List<MovementState> states) {}

    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static Vec3 vector(String[] fields, int at) {
        return new Vec3(
                Float.parseFloat(fields[at]), Float.parseFloat(fields[at + 1]), Float.parseFloat(fields[at + 2]));
    }

    private static Case read(String line) {
        var fields = line.split(",");
        require(fields.length == 33, "shared progress record width");
        return new Case(
                Integer.parseInt(fields[0]),
                Integer.parseInt(fields[1]),
                Float.parseFloat(fields[2]),
                Long.parseLong(fields[3]),
                Integer.parseInt(fields[4]),
                Integer.parseInt(fields[5]),
                vector(fields, 6),
                vector(fields, 9),
                vector(fields, 12),
                vector(fields, 15),
                List.of(vector(fields, 18), vector(fields, 21)),
                List.of(vector(fields, 24), vector(fields, 27)),
                vector(fields, 30));
    }

    private static TrajectoryConstraint oracle(Case row) {
        return new TrajectoryConstraint() {
            public TrajectoryConstraintStamp stamp() {
                return new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 91, 0);
            }

            public boolean contains(Vec3 point) {
                return row.category() != 3
                        && Float.isFinite(point.x())
                        && Float.isFinite(point.y())
                        && Float.isFinite(point.z());
            }

            public boolean permitsSegment(Vec3 from, Vec3 to, float radius) {
                return contains(from) && contains(to) && Float.isFinite(radius) && radius >= 0;
            }
        };
    }

    private static Prepared prepare(RGN sdk, Case row) {
        var profile = new AgentProfile(
                List.of(NavigationDomains.VOLUME),
                List.of(),
                .125f * row.scale(),
                .25f * row.scale(),
                2 * row.scale(),
                8 * row.scale(),
                8 * row.scale(),
                64 * row.scale(),
                3,
                false);
        var states = row.observed().stream()
                .map(p -> new MovementState(p, row.velocity(), Vec3.ZERO, row.forward(), row.up()))
                .toList();
        var config = MovingFormationConfig.configure(s -> s.behavior(MovingFormationMode.RIGID)
                .layout(l -> l.shape(FormationShape.LINE).spacing(row.scale()))
                .timing(t -> t.step(.125f).steps(row.maximumSteps()).hold(.25))
                .probe(4 * row.scale(), .25f * row.scale()));
        var guide = List.of(
                new NavigationTransform(row.root(), row.forward(), row.up()),
                new NavigationTransform(row.end(), row.forward(), row.up()));
        long first = row.variant() < 3 ? 1 : 2;
        try (var terrain = sdk.retainConstraint(oracle(row))) {
            var agents = List.of(
                    new MovingFormationAgent(
                            first, profile, states.get(0), terrain, profile.radius(), profile.radius()),
                    new MovingFormationAgent(
                            3 - first, profile, states.get(1), terrain, profile.radius(), profile.radius()));
            var timeline = sdk.movingFormation(agents, guide, config);
            var program = timeline.status() == PathResultStatus.SUCCESS
                    ? sdk.prepareMovingFormation(agents, guide, config, ExecutionControl.defaults())
                    : null;
            return new Prepared(timeline, program, states);
        }
    }

    private static int replay(Case row, Prepared prepared, MovingFormationProgram program) {
        var timeline = program.snapshot();
        require(timeline.equals(prepared.timeline()), "retained Java timeline survives input oracle closure");
        require(timeline.tracks().size() == 2, "Java complete shared progress tracks");
        var count = timeline.tracks().getFirst().points().size();
        for (int i = 0; i < 2; ++i) {
            var track = timeline.tracks().get(i);
            require(
                    track.points().size() == count
                            && track.points()
                                    .getFirst()
                                    .position()
                                    .equals(row.observed().get(i))
                            && track.points()
                                    .getLast()
                                    .position()
                                    .equals(row.target().get(i)),
                    "Java shared corpus preserves exact world endpoints");
        }
        var states = prepared.states();
        long point = 0;
        boolean completed = false;
        int updates = 0;
        for (; updates < count && !completed; ++updates) {
            var next = program.stepAt(point, states);
            require(
                    next.status() == PathResultStatus.SUCCESS && next.states().size() == 2 && next.nextPoint() < count,
                    "Java whole retained proposal after input oracle closure");
            point = next.nextPoint();
            states = next.states();
            for (int i = 0; i < 2; ++i)
                require(
                        states.get(i)
                                .position()
                                .equals(timeline.tracks()
                                        .get(i)
                                        .points()
                                        .get(Math.toIntExact(point))
                                        .position()),
                        "Java retained proposal equals its exact native forecast");
            completed = next.completed();
        }
        require(completed && timeline.steps() > 0, "Java shared progress completes");
        for (var state : states)
            require(
                    state.velocity().equals(Vec3.ZERO) && state.acceleration().equals(Vec3.ZERO),
                    "Java shared progress ends at rest");
        return updates;
    }

    private static boolean runCase(RGN sdk, Case row) {
        var prepared = prepare(sdk, row);
        try (var program = prepared.program()) {
            var timeline = prepared.timeline();
            boolean matched = timeline.status().ordinal() == row.status()
                    && timeline.failure().ordinal() == row.failure();
            int updates = 0;
            if (matched && timeline.status() == PathResultStatus.SUCCESS) updates = replay(row, prepared, program);
            else if (matched)
                require(
                        timeline.tracks().isEmpty() && timeline.frames().isEmpty(),
                        "Java refusal has no partial candidate");
            System.out.println("public_formation_progress category=" + row.category() + " variant=" + row.variant()
                    + " status=" + timeline.status().ordinal() + " failure="
                    + timeline.failure().ordinal()
                    + " steps=" + timeline.steps() + " updates=" + updates + " matched=" + (matched ? 1 : 0));
            return matched;
        }
    }

    static void run(RGN sdk) {
        var resource = Objects.requireNonNull(
                JavaMovingFormationProgressTest.class.getResourceAsStream("/formation-progress.csv"),
                "shared progress corpus");
        try (var source = new BufferedReader(new InputStreamReader(resource, StandardCharsets.UTF_8))) {
            require(source.readLine() != null, "shared progress header");
            int count = 0;
            boolean matched = true;
            for (String line; (line = source.readLine()) != null; ++count)
                matched = runCase(sdk, read(line)) && matched;
            require(count == 30 && matched, "all shared Java progress cases match");
        } catch (IOException error) {
            throw new UncheckedIOException(error);
        }
    }
}
