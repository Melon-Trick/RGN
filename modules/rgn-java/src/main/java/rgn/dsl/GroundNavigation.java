// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.Objects;
import rgn.GroundHost;
import rgn.GroundHost.AnchorValidator;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Plan;
import rgn.GroundRequest;
import rgn.GroundRequest.Mesh;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

/** Assemble one request while keeping the native plan and its full control surface. */
public final class GroundNavigation {
    /** The host keeps mesh inputs stable through the synchronous open call. */
    public record World(Revision revision, Mesh mesh, Vec3 gravity) {
        public World {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(mesh);
            Objects.requireNonNull(gravity);
        }
    }

    private final GroundPlanner planner;

    public GroundNavigation(GroundPlanner planner) {
        this.planner = Objects.requireNonNull(planner);
    }

    public Request agent(long body) {
        return new Request(planner, body);
    }

    public static final class Request {
        private final GroundPlanner planner;
        private final long body;
        private GroundProfile profile;
        private World world;
        private State initial;
        private State destination;
        private AnchorValidator anchors;

        private Request(GroundPlanner planner, long body) {
            this.planner = planner;
            this.body = body;
        }

        public Request usingProfile(GroundProfile value) {
            profile = Objects.requireNonNull(value);
            return this;
        }

        public Request in(World value) {
            world = Objects.requireNonNull(value);
            return this;
        }

        public Request from(State state) {
            initial = Objects.requireNonNull(state);
            return this;
        }

        public Request goal(State state) {
            destination = Objects.requireNonNull(state);
            return this;
        }

        public Request validateAnchors(AnchorValidator validator) {
            anchors = Objects.requireNonNull(validator);
            return this;
        }

        /** Opens an ordinary native plan. The caller owns its close and admission. */
        public Plan open(Revision revision, GroundHost host) {
            if (profile == null || world == null || initial == null || destination == null) {
                throw new IllegalStateException("Ground request requires profile, world, start and goal");
            }
            var request = new GroundRequest(world.revision(), Objects.requireNonNull(revision), body, world.mesh(),
                world.gravity(), initial, destination, profile.movements(), profile.routing(), profile.limits());
            return anchors == null ? planner.openWithOptions(request, host, profile.options())
                : planner.openWithOptions(request, host, anchors, profile.options());
        }
    }
}
