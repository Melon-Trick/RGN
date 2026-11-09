// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.movement.AnchorValidator;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundProfileHandle;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.Revision;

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
        private GroundProfileHandle resolved;
        private NavigationProfile shared;
        private GroundSource source;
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
            resolved = null;
            shared = null;
            source = null;
            return this;
        }

        public Request usingProfile(GroundProfileHandle value) {
            resolved = Objects.requireNonNull(value);
            profile = null;
            shared = null;
            source = null;
            return this;
        }

        public Request usingProfile(NavigationProfile value, GroundSource routing) {
            Objects.requireNonNull(value);
            source = Objects.requireNonNull(routing);
            shared = value;
            resolved = null;
            profile = null;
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
        public NavigationPlan open(Revision revision, GroundHost host) {
            if (shared != null) {
                throw new IllegalStateException("A shared navigation profile requires explicit attempt limits");
            }
            var attempt = attempt(revision);
            if (resolved != null) {
                return resolved.open(attempt, host, anchors);
            }
            var request = new GroundRequest(world.revision(), revision, body, world.mesh(),
                world.gravity(), initial, destination, profile.movements(), profile.routing(), profile.limits());
            return anchors == null ? planner.openWithOptions(request, host, profile.options())
                : planner.openWithOptions(request, host, anchors, profile.options());
        }

        public NavigationPlan open(Revision revision, GroundHost host, AttemptLimits limits) {
            if (shared != null) {
                return shared.openGround(attempt(revision), source, Objects.requireNonNull(limits), host, anchors);
            }
            if (resolved == null) {
                throw new IllegalStateException("Attempt limits require a resolved Ground profile");
            }
            return resolved.open(attempt(revision), host, anchors, Objects.requireNonNull(limits));
        }

        public GroundSession openSession(Revision revision, SessionRevisions revisions, GroundHost snapshot,
                                         MovementValidator live, AttemptLimits limits) {
            return openSession(revision, revisions, snapshot, live, limits, null);
        }

        public GroundSession openSession(Revision revision, SessionRevisions revisions, GroundHost snapshot,
                                         MovementValidator live, AttemptLimits limits, SessionBinding following) {
            if (shared == null || anchors != null) {
                throw new IllegalStateException("A Ground session requires a shared profile and source without a static anchor validator");
            }
            return shared.openGroundSession(attempt(revision), source, Objects.requireNonNull(limits),
                revisions, snapshot, live, following);
        }

        public NavigationPlan openOriented(Revision revision, GroundHost host, AttemptLimits limits, Binding following) {
            if (shared == null) {
                throw new IllegalStateException("Oriented opening requires a shared navigation profile");
            }
            return shared.openGroundWithOrientation(attempt(revision), source, limits, host, anchors, following);
        }

        private Attempt attempt(Revision revision) {
            if ((profile == null && resolved == null && shared == null)
                || world == null || initial == null || destination == null) {
                throw new IllegalStateException("Ground request requires profile, world, start and goal");
            }
            return new Attempt(world.revision(), Objects.requireNonNull(revision), body, world.mesh(),
                world.gravity(), initial, destination);
        }
    }
}
