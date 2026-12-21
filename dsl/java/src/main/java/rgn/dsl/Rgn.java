// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.Objects;
import java.util.Optional;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;

/** Entry point for a preconfigured application host. */
public final class Rgn {
    private Rgn() {}

    public static RuntimeBuilder runtime() { return new RuntimeBuilder(); }

    public static final class RuntimeBuilder {
        private LocalHost host;
        private RuntimeBuilder() {}

        public RuntimeBuilder host(LocalHost value) {
            host = Objects.requireNonNull(value);
            return this;
        }

        public Result<Engine> build() {
            if (host == null || !host.valid())
                return Result.failure(MissionStatus.INVALID_INPUT, Optional.empty());
            return Result.ready(new Engine(host));
        }
    }

    public static final class Engine implements AutoCloseable {
        private final LocalHost host;
        private boolean closed;
        private Engine(LocalHost host) { this.host = host; }

        private void check() {
            host.checkAccess();
            if (closed)
                throw new IllegalStateException("Closed engine");
        }

        public RobotBuilder robot(long body) {
            check();
            return new RobotBuilder(this, body);
        }

        @Override public void close() {
            host.checkAccess();
            closed = true;
        }
    }

    public static final class RobotBuilder {
        private final Engine engine;
        private final long body;

        private RobotBuilder(Engine engine, long body) {
            this.engine = engine;
            this.body = body;
        }

        public Result<Robot> build() {
            engine.check();
            if (engine.host.body() != body)
                return Result.failure(MissionStatus.INVALID_INPUT, Optional.empty());
            return Result.ready(new Robot(engine.host));
        }
    }

    public static final class Robot implements AutoCloseable {
        private final LocalHost host;
        private boolean closed;
        private Robot(LocalHost host) { this.host = host; }

        private void check() {
            host.checkAccess();
            if (closed)
                throw new IllegalStateException("Closed robot");
        }

        public Travel travelTo(MissionValue destination) {
            check();
            return new Travel(this, Objects.requireNonNull(destination));
        }

        @Override public void close() {
            host.checkAccess();
            closed = true;
        }
    }

    public static final class Travel {
        private final Robot robot;
        private final MissionValue destination;

        private Travel(Robot robot, MissionValue destination) {
            this.robot = robot;
            this.destination = destination;
        }

        public Result<Trip> start() {
            robot.check();
            return robot.host.start(destination);
        }
    }
}
