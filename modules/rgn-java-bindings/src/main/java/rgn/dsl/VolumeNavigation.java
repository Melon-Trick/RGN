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
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest.Attempt;
import rgn.navigation.volume.VolumeRequest.AttemptLimits;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.Revision;

/** Compose one Volume attempt around a domain-independent native profile. */
public final class VolumeNavigation {
    public record World(Revision revision, Domain domain, Vec3 gravity) {
        public World {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(domain);
            Objects.requireNonNull(gravity);
        }
    }

    public Request agent(long body) {
        return new Request(body);
    }

    public static final class Request {
        private final long body;
        private NavigationProfile profile;
        private World world;
        private State initial;
        private State destination;
        private List<Variant> variants;

        private Request(long body) {
            this.body = body;
        }

        public Request usingProfile(NavigationProfile value) {
            profile = Objects.requireNonNull(value);
            return this;
        }

        public Request in(World value) {
            world = Objects.requireNonNull(value);
            return this;
        }

        public Request variants(List<Variant> value) {
            variants = List.copyOf(value);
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

        public NavigationPlan open(Revision revision, VolumeHost host, AttemptLimits limits) {
            var attempt = attempt(revision, limits);
            return profile.openVolume(attempt, host);
        }

        public NavigationPlan openOriented(Revision revision, VolumeHost host, AttemptLimits limits, Binding following) {
            var attempt = attempt(revision, limits);
            return profile.openVolumeWithOrientation(attempt, host, following);
        }

        public NavigationSession openSession(Revision revision, SessionRevisions revisions, VolumeHost snapshot,
                                             MovementValidator live, AttemptLimits limits) {
            return openSession(revision, revisions, snapshot, live, limits, null);
        }

        public NavigationSession openSession(Revision revision, SessionRevisions revisions, VolumeHost snapshot,
                                             MovementValidator live, AttemptLimits limits, SessionBinding following) {
            var attempt = attempt(revision, limits);
            return profile.openVolumeSession(attempt, revisions, snapshot, live, following);
        }

        private Attempt attempt(Revision revision, AttemptLimits limits) {
            if (profile == null || world == null || initial == null || destination == null || variants == null) {
                throw new IllegalStateException("Volume request requires profile, world, variants, start and goal");
            }
            return new Attempt(world.revision(), Objects.requireNonNull(revision), body, world.domain(),
                world.gravity(), initial, destination, variants, Objects.requireNonNull(limits));
        }
    }
}
