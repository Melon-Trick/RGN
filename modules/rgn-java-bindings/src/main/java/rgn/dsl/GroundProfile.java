// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.List;
import java.util.Objects;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.CubicMovement;
import rgn.navigation.NavigationOptions;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundProfileHandle.NamedMove;
import rgn.navigation.ground.GroundProfileHandle.SetupLimits;
import rgn.navigation.ground.GroundProfileHandle;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.support.Revision;

/** Reusable Ground profile input. RGN resolves it when opening a native plan. */
public record GroundProfile(List<CubicMovement> movements, Settings routing, Limits limits, NavigationOptions options) {
    public GroundProfile {
        movements = List.copyOf(movements);
        Objects.requireNonNull(routing, "routing");
        Objects.requireNonNull(limits, "limits");
        Objects.requireNonNull(options, "options");
    }

    public static Builder profile() {
        return new Builder();
    }

    public static final class Builder {
        private List<CubicMovement> movements;
        private List<NamedMove> catalogue;
        private List<String> selection;
        private Settings routing;
        private Limits limits;
        private PlanSmoothing.Settings smoothing;
        private PathFollowing.Settings following;

        private Builder() {}

        public Builder movements(List<CubicMovement> selection) {
            movements = List.copyOf(selection);
            catalogue = null;
            this.selection = null;
            return this;
        }

        public Builder movements(List<NamedMove> available, List<String> selectedKeys) {
            var entries = List.copyOf(available);
            var keys = List.copyOf(selectedKeys);
            catalogue = entries;
            selection = keys;
            movements = null;
            return this;
        }

        public Builder routing(Settings settings) {
            routing = Objects.requireNonNull(settings);
            return this;
        }

        public Builder smoothing(PlanSmoothing.Settings settings) {
            smoothing = Objects.requireNonNull(settings);
            return this;
        }

        public Builder following(PathFollowing.Settings settings) {
            following = Objects.requireNonNull(settings);
            return this;
        }

        public Builder limits(Limits value) {
            limits = Objects.requireNonNull(value);
            return this;
        }

        public GroundProfile build() {
            if (movements == null || routing == null || limits == null) {
                throw new IllegalStateException("Ground profile requires movements, routing and limits");
            }
            return new GroundProfile(movements, routing, limits, new NavigationOptions(smoothing, following));
        }

        /** Resolve native settings and movement models before opening any attempt. */
        public GroundProfileHandle resolve(GroundPlanner planner, Revision profile, Revision catalogueRevision,
                                           SetupLimits setup) {
            if (catalogue == null || routing == null || limits == null) {
                throw new IllegalStateException("Native Ground profile requires a named catalogue, routing and limits");
            }
            return planner.resolveProfile(profile, catalogueRevision, catalogue, selection, routing, limits,
                setup, new NavigationOptions(smoothing, following));
        }
    }
}
