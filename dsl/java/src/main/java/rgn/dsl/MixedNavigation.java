// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.List;
import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.movement.MovementValidator;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.geometry.PlacementRotation;
import rgn.navigation.mixed.MixedRequest.ProfilePort;
import rgn.navigation.mixed.MixedRequest.VolumeGeometry;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.support.Revision;

/** Compose a Ground–Volume–Ground attempt around a shared native profile. */
public final class MixedNavigation {
    public record World(Revision revision, Mesh ground, VolumeGeometry volume, Vec3 gravity) {
        public World {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(ground);
            Objects.requireNonNull(volume);
            Objects.requireNonNull(gravity);
        }
    }

    public Request agent(long body) { return new Request(body); }

    public static final class Request {
        private final long body;
        private NavigationProfile profile;
        private World world;
        private GroundSource groundSource;
        private State initial;
        private State destination;
        private ProfilePort departure;
        private ProfilePort arrival;
        private List<String> groundMovements;
        private List<String> volumeMovements;
        private PlacementRotation frame;

        private Request(long body) { this.body = body; }

        public Request usingProfile(NavigationProfile value) {
            profile = Objects.requireNonNull(value);
            return this;
        }

        public Request in(World value) {
            world = Objects.requireNonNull(value);
            return this;
        }

        public Request groundSource(GroundSource value) {
            groundSource = Objects.requireNonNull(value);
            return this;
        }

        public Request groundMovements(List<String> value) {
            groundMovements = List.copyOf(value);
            return this;
        }

        public Request volumeMovements(List<String> value) {
            volumeMovements = List.copyOf(value);
            return this;
        }

        public Request through(ProfilePort outbound, ProfilePort inbound) {
            Objects.requireNonNull(outbound);
            arrival = Objects.requireNonNull(inbound);
            departure = outbound;
            return this;
        }

        public Request volumeFrame(PlacementRotation value) {
            frame = Objects.requireNonNull(value);
            return this;
        }

        public Request from(State value) {
            initial = Objects.requireNonNull(value);
            return this;
        }

        public Request goal(State value) {
            destination = Objects.requireNonNull(value);
            return this;
        }

        public NavigationPlan open(Revision revision, GroundHost host, Classifier classifier,
                                   AttemptLimits limits) {
            var attempt = attempt(revision, limits);
            return frame == null ? profile.openMixed(attempt, host, classifier)
                                 : profile.openMixed(attempt, host, classifier, frame);
        }

        public NavigationPlan openOriented(Revision revision, GroundHost host,
                                           Classifier classifier, AttemptLimits limits,
                                           Binding following) {
            var attempt = attempt(revision, limits);
            return profile.openMixedWithOrientation(attempt, host, classifier, frame, following);
        }

        public MixedSession openSession(Revision revision, SessionRevisions revisions,
                                        GroundHost snapshot, Classifier classifier,
                                        MovementValidator live, AttemptLimits limits) {
            return openSession(revision, revisions, snapshot, classifier, live, limits, null);
        }

        public MixedSession openSession(Revision revision, SessionRevisions revisions,
                                        GroundHost snapshot, Classifier classifier,
                                        MovementValidator live, AttemptLimits limits,
                                        SessionBinding following) {
            var attempt = attempt(revision, limits);
            return profile.openMixedSession(attempt, revisions, snapshot, classifier, live, frame,
                                            following);
        }

        private MixedRequest.Attempt attempt(Revision revision, AttemptLimits limits) {
            if (profile == null || world == null || groundSource == null || initial == null ||
                destination == null || departure == null || groundMovements == null ||
                volumeMovements == null) {
                throw new IllegalStateException(
                    "Mixed request requires profile, world, source, roles, ports, start and goal");
            }
            var ground = new Attempt(world.revision(), Objects.requireNonNull(revision), body,
                                     world.ground(), world.gravity(), initial, destination);
            return new MixedRequest.Attempt(ground, groundSource, limits, world.volume(), departure,
                                            arrival, groundMovements, volumeMovements);
        }
    }
}
